/***************************************************************************
*                           STAR WARS REALITY 1.0                          *
*--------------------------------------------------------------------------*
* Star Wars Reality Code Additions and changes from the Smaug Code         *
* copyright (c) 1997, 1998 by Sean Cooper                                  *
* -------------------------------------------------------------------------*
* Starwars and Starwars Names copyright (c) Lucasfilm Ltd.                 *
*--------------------------------------------------------------------------*
* SMAUG 1.0 (C) 1994, 1995, 1996 by Derek Snider                           *
* SMAUG code team: Thoric, Altrag, Blodkai, Narn, Haus,                    *
* Scryn, Rennard, Swordbearer, Gorog, Grishnakh and Tricops                *
* ------------------------------------------------------------------------ *
* Merc 2.1 Diku Mud improvments copyright (C) 1992, 1993 by Michael        *
* Chastain, Michael Quan, and Mitchell Tse.                                *
* Original Diku Mud copyright (C) 1990, 1991 by Sebastian Hammer,          *
* Michael Seifert, Hans Henrik St{rfeldt, Tom Madsen, and Katja Nyboe.     *
* ------------------------------------------------------------------------ *
*            Main mud header file            *
****************************************************************************/

#include <stdlib.h>
#include <limits.h>
#include <sys/cdefs.h>
#include <sys/time.h>
#include <math.h>

/* #include <malloc_dbg.h> */

typedef  int            ch_ret;
typedef  int            obj_ret;

/*
 * Accommodate old non-Ansi compilers.
 */
#if defined(TRADITIONAL)
#define const
#define args( list )       ( )
#define DECLARE_DO_FUN( fun )    void fun( )
#define DECLARE_SPEC_FUN( fun )     bool fun( )
#define DECLARE_SPELL_FUN( fun ) ch_ret fun( )
#else
#define args( list )       list
#define DECLARE_DO_FUN( fun )    DO_FUN    fun
#define DECLARE_SPEC_FUN( fun )     SPEC_FUN  fun
#define DECLARE_SPELL_FUN( fun ) SPELL_FUN fun
#endif


/*
 * Short scalar types.
 * Diavolo reports AIX compiler has bugs with short types.
 */
#if   !defined(FALSE)
#define FALSE   0
#endif

#if   !defined(TRUE)
#define TRUE    1
#endif

#if   !defined(BERR)
#define BERR    255
#endif

#if   defined(_AIX)
#if   !defined(const)
#define const
#endif
typedef int          sh_int;
typedef int          bool;
#define unix
#else
/* I don't want shorts anymore, it is pointless. - Lajos
typedef short    int       sh_int;
 */
typedef int          sh_int;
typedef unsigned char         bool;
#endif

/*
 * Structure types.
 */
typedef struct affect_data    AFFECT_DATA;
typedef struct area_data      AREA_DATA;
typedef struct  auction_data            AUCTION_DATA; /* auction data */
typedef struct ban_data    BAN_DATA;
typedef struct extracted_char_data  EXTRACT_CHAR_DATA;
typedef struct char_data      CHAR_DATA;
typedef struct hunt_hate_fear    HHF_DATA;
typedef struct fighting_data     FIGHT_DATA;
typedef struct descriptor_data      DESCRIPTOR_DATA;
typedef struct exit_data      EXIT_DATA;
typedef struct extra_descr_data  EXTRA_DESCR_DATA;
typedef struct help_data      HELP_DATA;
typedef struct menu_data      MENU_DATA;
typedef struct mob_index_data    MOB_INDEX_DATA;
typedef struct note_data      NOTE_DATA;
typedef struct comment_data      COMMENT_DATA;
typedef struct board_data     BOARD_DATA;
typedef struct obj_data    OBJ_DATA;
typedef struct obj_index_data    OBJ_INDEX_DATA;
typedef struct pc_data        PC_DATA;
typedef struct reset_data     RESET_DATA;
typedef struct room_index_data      ROOM_INDEX_DATA;
typedef struct shop_data      SHOP_DATA;
typedef struct repairshop_data      REPAIR_DATA;
typedef struct time_info_data    TIME_INFO_DATA;
typedef struct hour_min_sec      HOUR_MIN_SEC;
typedef struct weather_data      WEATHER_DATA;
typedef struct  bounty_data             BOUNTY_DATA;
typedef struct  planet_data      PLANET_DATA;
typedef struct  guard_data    GUARD_DATA;
typedef struct  space_data              SPACE_DATA;
typedef struct	neighbor_data		NEIGHBOR_DATA; /* FB */
typedef struct  clan_data               CLAN_DATA;
typedef struct  pol_data                POL_DATA;
typedef struct  rank_data               RANK_DATA;
typedef struct  roster_data             ROSTER_DATA;
typedef struct  ship_data               SHIP_DATA;
typedef struct  missile_data            MISSILE_DATA;
typedef struct  tourney_data            TOURNEY_DATA;
typedef struct mob_prog_data     MPROG_DATA;
typedef struct mob_prog_act_list MPROG_ACT_LIST;
typedef  struct   editor_data    EDITOR_DATA;
typedef struct teleport_data     TELEPORT_DATA;
typedef struct timer_data     TIMER;
typedef struct  godlist_data     GOD_DATA;
typedef struct system_data    SYSTEM_DATA;
typedef  struct   smaug_affect      SMAUG_AFF;
typedef struct  who_data                WHO_DATA;
typedef  struct   skill_type     SKILLTYPE;
typedef  struct   social_type    SOCIALTYPE;
typedef  struct   cmd_type    CMDTYPE;
typedef  struct   killed_data    KILLED_DATA;
typedef struct wizent         WIZENT;
typedef struct  cargo_data              CARGO_DATA;
typedef struct weapon_data             WEAPON_DATA;
typedef struct component_data          COMPONENT_DATA;
typedef struct component_list          COMPONENT_LIST;
typedef struct caffect                 CAFFECT;
typedef struct object_schematic        OBJ_SCHEMATIC;     /* I seem to be using this one instinctively - Lajos */
typedef struct object_schematic        OBJECT_SCHEMATIC;
typedef struct home_data               HOME_DATA;
typedef  struct   race_data      RACE_DATA;
typedef  struct   dossier_data   DOSSIER_DATA;
typedef  struct   appendage_data APPENDAGE_DATA;
typedef  struct   account_data   ACCOUNT_DATA;
typedef  struct   player_info    PLAYER_INFO;

/*
 * Function types.
 */
typedef  void  DO_FUN      args( ( CHAR_DATA *ch, char *argument ) );
typedef bool   SPEC_FUN args( ( CHAR_DATA *ch ) );
typedef ch_ret SPELL_FUN   args( ( int sn, int level, CHAR_DATA *ch, void *vo ) );

#define DUR_CONV  23.333333333333333333333333
#define HIDDEN_TILDE '*'

#define BV00      (1 <<  0)
#define BV01      (1 <<  1)
#define BV02      (1 <<  2)
#define BV03      (1 <<  3)
#define BV04      (1 <<  4)
#define BV05      (1 <<  5)
#define BV06      (1 <<  6)
#define BV07      (1 <<  7)
#define BV08      (1 <<  8)
#define BV09      (1 <<  9)
#define BV10      (1 << 10)
#define BV11      (1 << 11)
#define BV12      (1 << 12)
#define BV13      (1 << 13)
#define BV14      (1 << 14)
#define BV15      (1 << 15)
#define BV16      (1 << 16)
#define BV17      (1 << 17)
#define BV18      (1 << 18)
#define BV19      (1 << 19)
#define BV20      (1 << 20)
#define BV21      (1 << 21)
#define BV22      (1 << 22)
#define BV23      (1 << 23)
#define BV24      (1 << 24)
#define BV25      (1 << 25)
#define BV26      (1 << 26)
#define BV27      (1 << 27)
#define BV28      (1 << 28)
#define BV29      (1 << 29)
#define BV30      (1 << 30)
#define BV31      (1 << 31)
#define BV32      (1 << 32)
/* 32 USED! DO NOT ADD MORE! SB */

/*
 * String and memory management parameters.
 */
#define MAX_KEY_HASH        2048
#define MAX_STRING_LENGTH   4096  /* buf */
#define MAX_INPUT_LENGTH    1024  /* arg */
#define MAX_INBUF_SIZE      1024

#define HASHSTR          /* use string hashing */

#define  MAX_LAYERS      8 /* maximum clothing layers */
#define MAX_NEST         100  /* maximum container nesting */

#define MAX_KILLTRACK      20 /* track mob vnums killed */

/*
 * Game parameters.
 * Increase the max'es if you add more of something.
 * Adjust the pulse numbers to suit yourself.
 */
#define MAX_EXP_WORTH          500000
#define MIN_EXP_WORTH         25

#define MAX_REXITS         20 /* Maximum exits allowed in 1 room */
#define MAX_SKILL         500
#define MAX_ABILITY        10
#define MAX_RACE           32
#define MAX_NPC_RACE       91
#define MAX_LEVEL         107
#define MAX_CLAN           50
#define MAX_PLANET        100
#define MAX_SHIP                 1000
#define MAX_BOUNTY                255
#define MAX_GOV                   255
#define MAX_MODULES        99
#define LV_MOD             500    /* Used as part of engineering xp gains. */
#define CRAFTING_MOD       LV_MOD
#define SKILL_MOD          50     /* Used for silent skill use xp gains. */

#define MIN_HP           2
#define MAX_HP         100

#define  MAX_HERB       30
#define  MAX_EXPLOSIVE  30
#define  MAX_MEDICINE   30

#define LEVEL_HERO         (MAX_LEVEL - 5)
#define LEVEL_IMMORTAL        (MAX_LEVEL - 6)
#define LEVEL_SUPREME         MAX_LEVEL
#define LEVEL_INFINITE        (MAX_LEVEL - 1)
#define LEVEL_ETERNAL         (MAX_LEVEL - 1)
#define LEVEL_IMPLEMENTOR     (MAX_LEVEL - 1)
#define LEVEL_SUB_IMPLEM      (MAX_LEVEL - 2)
#define LEVEL_ASCENDANT       (MAX_LEVEL - 2)
#define LEVEL_GREATER         (MAX_LEVEL - 2)
#define LEVEL_GOD             (MAX_LEVEL - 3)
#define LEVEL_LESSER          (MAX_LEVEL - 4)
#define LEVEL_TRUEIMM         (MAX_LEVEL - 3)
#define LEVEL_DEMI            (MAX_LEVEL - 4)
#define LEVEL_SAVIOR          (MAX_LEVEL - 4)
#define LEVEL_CREATOR         (MAX_LEVEL - 4)
#define LEVEL_ACOLYTE         (MAX_LEVEL - 4)
#define LEVEL_NEOPHYTE        (MAX_LEVEL - 4)
#define LEVEL_AVATAR          (LEVEL_IMMORTAL - 1)

#define LEVEL_LOG        LEVEL_LESSER
#define LEVEL_HIGOD         LEVEL_GOD

#include "alias.h"
#include "liquids.h"

#define PULSE_PER_SECOND       4
#define PULSE_MINUTE              ( 60 * PULSE_PER_SECOND)
#define PULSE_VIOLENCE            (  3 * PULSE_PER_SECOND)
#define PULSE_MOBILE              (  4 * PULSE_PER_SECOND)
#define PULSE_TICK                ( 70 * PULSE_PER_SECOND)
#define PULSE_AREA                ( 60 * PULSE_PER_SECOND)
#define PULSE_AUCTION             ( 10 * PULSE_PER_SECOND)
#define PULSE_SPACE               ( 10 * PULSE_PER_SECOND)
#define PULSE_TAXES               ( 60 * PULSE_MINUTE)


/*
 * Subclass defines (by Raijen)
 * Significant changes by Arcturus
 */
#define SUBCLASS_NONE		 0
#define SUBCLASS_SNIPER		 1
#define SUBCLASS_TANK		 2
#define SUBCLASS_MARTIST	 3
#define SUBCLASS_WFOCUS		 4
#define SUBCLASS_ADVBLAST	 5
#define SUBCLASS_WEAPONSMITH     5
#define SUBCLASS_ADVARMOR	 6
#define SUBCLASS_TAILOR          6
#define SUBCLASS_QUICKWORK	 7
#define SUBCLASS_JACKOFTRADES    8
#define SUBCLASS_SNEAK  	 9
#define SUBCLASS_STEALTH_HUNT	 10
#define SUBCLASS_OFFICER	 11
#define SUBCLASS_SENATOR	 12
#define SUBCLASS_BLADEMASTER     13
#define SUBCLASS_DOCTOR          14
#define SUBCLASS_PARAMEDIC       15
#define SUBCLASS_SOLDIER         16
#define SUBCLASS_MECHANIC        17
#define SUBCLASS_SURVIVOR        18
#define SUBCLASS_FORCE_SENSITIVE 19
#define SUBCLASS_JEDI            20
#define SUBCLASS_PRODIGY         21
#define SUBCLASS_SITH_HUNTER     22
#define SUBCLASS_FALSE_PROPHET   23
#define SUBCLASS_JURYRIGGER      24
#define SUBCLASS_GENIUS          25
#define SUBCLASS_MERCENARY       26
#define SUBCLASS_MAX             27

/* Weapons information */
#define MAX_WEAPON_COUNT    99

#define FWEAPON_NONE             0  /* Unarmed */
#define FWEAPON_AXE              1  /* Axe */
#define FWEAPON_BLADE            2  /* Blade */
#define FWEAPON_LIGHTSABER       3  /* Lightsaber */
#define FWEAPON_WHIP             4  /* Whip */
#define FWEAPON_SLUGTHROWER      5  /* Gun */
#define FWEAPON_BLASTER          6  /* Blaster */
#define FWEAPON_FLAMETHROWER     7  /* Flamethrower */
#define FWEAPON_BLUDGEON         8  /* Hammer, Mace */
#define FWEAPON_BOWCASTER        9  /* Bowcaster */
#define FWEAPON_SWORD            10 /* Sword */
#define FWEAPON_SPEAR            11 /* Spear */
#define FWEAPON_FLECHETTE        12 /* Flechette, scattergun */
#define FWEAPON_IMPROVISED       13 /* Improvisational Weapon */
#define FWEAPON_MAX              14 /* No more weapons past this point, put weapons before it. */

#define MAX_OBJECT_SCHEMATIC 300
#define MAX_OBJ_SCHEMATIC MAX_OBJECT_SCHEMATIC

extern WEAPON_DATA * weapons_table[MAX_WEAPON_COUNT];
extern OBJECT_SCHEMATIC *schematics_table[MAX_OBJECT_SCHEMATIC];
extern char *  const weapon_type[FWEAPON_MAX];
extern char *  const weapon_flags[];
extern char *  const component_flags[];
extern char *  const cmd_category_names[];
extern char *  const schematic_flags[];
extern sh_int top_race;
extern sh_int top_weapon;
extern sh_int top_schematic;

sh_int get_weapontype(char *name);
void save_weapons( );
int get_risflag( char *flag );
int get_damtype( char *flag );
int get_component_flag( char *flag );
int get_weapon_flag( char *flag );
int get_schematic_flag( char *flag );
void transfer_affects( OBJ_DATA *first, OBJ_DATA *new );        /* Transfer affects between objects */
void transfer_affectlist( CAFFECT *affect, OBJ_DATA *obj, CHAR_DATA *ch, int level ); /* Transfer affects to an object */
void condense_apply_types( OBJ_DATA *obj ); /* Condense affects on objects */

void save_schematics( );
OBJECT_SCHEMATIC *get_schematic( char *name );
OBJECT_SCHEMATIC *get_schematic_by_sn( int sn );
OBJECT_SCHEMATIC *get_schematic( char *name );
void crafting_skill_xp( CHAR_DATA *ch, int sn );
void craft( CHAR_DATA *ch, char *argument );

void remove_component( WEAPON_DATA *weapon, int cn);
void unload_component( COMPONENT_DATA *component );
void remove_attack( WEAPON_DATA *weapon, int an ); 
WEAPON_DATA *get_weapon_by_sn( int sn );
WEAPON_DATA *get_weapon( char *name );

#define MAX_WEAPON_MSG    100
#define DAM_FIRE          RIS_FIRE
#define DAM_COLD          RIS_COLD
#define DAM_ELECTRICITY   RIS_ELECTRICITY
#define DAM_ENERGY        RIS_ENERGY
#define DAM_BLUNT         RIS_BLUNT
#define DAM_PIERCE        RIS_PIERCE
#define DAM_SLASH         RIS_SLASH
#define DAM_ACID          RIS_ACID
#define DAM_POISON        RIS_POISON
#define DAM_DRAIN         RIS_DRAIN
#define MAX_DAMAGE_TYPE   10

extern char * const    damage_name [MAX_DAMAGE_TYPE];
sh_int get_weapon_type (char *name );
bool uses_ammo( OBJ_DATA *wield );
bool can_reload(OBJ_DATA *weapon, OBJ_DATA *ammo);
void reload_message(CHAR_DATA *ch, OBJ_DATA *weapon);
void load_weapon(CHAR_DATA *ch, OBJ_DATA *weapon, OBJ_DATA *ammo);
void unload_message(CHAR_DATA *ch, OBJ_DATA *weapon);
sh_int get_weapon_sn( char *name );

#define MAX_BALANCE       3
#define MAX_PRIORITY      3
#define MIN_BALANCE       1
#define MIN_PRIORITY      1

#define IS_VOWEL(a)       a == 'a' || a == 'e' || a == 'i' || a == 'o' || a == 'u'

#define MAX_WEAPON_COMPONENT 20
#define MAX_OBJECT_COMPONENT MAX_WEAPON_COMPONENT
#define MAX_COMPONENT        MAX_WEAPON_COMPONENT

#define COMPONENT_OBJ_TYPE 0
#define COMPONENT_OBJ_VNUM 1

#define COMPONENT_REQUIRED        BV00 /* Required to craft it */
#define COMPONENT_TRANSFER_AFFECT BV01 /* Transfers affects of components */
#define COMPONENT_AFFECT_DAMAGE   BV02 /* Quality affects damage potential */
#define COMPONENT_AFFECT_LEVEL    COMPONENT_AFFECT_DAMAGE /* This is a more accurate description for dice formulae */
#define COMPONENT_NOT_CONSUMED    BV03 /* Not consumed in the crafting */
#define COMPONENT_SECRET          BV04 /* Not displayed to players as a component */
#define COMPONENT_AMMO            BV05 /* Considered as initial ammunition */
#define COMPONENT_OBJECT_VALUE    BV06 /* Transfers values */
#define COMPONENT_SALVAGEABLE     BV07 /* Salvage? */
#define COMPONENT_TRANSFER_EXTRA  BV08 /* Transfers extra flags */
#define COMPONENT_BASE_LEVEL      BV09 /* Quality sets the dice roll base value */
#define COMPONENT_NAME            BV10 /* Takes the base name */
#define COMPONENT_LIQUID          BV11 /* Requires a liquid not the item itself. */
#define COMPONENT_ALCOHOL         BV12 /* Requires alcohol specifically */
#define COMPONENT_NOT_ALCOHOL     BV13 /* Requires the liquid not be alcohol */
#define COMPONENT_COMBINED_VALUES BV14 /* Combines values together */ 
#define MAX_COMPONENT_FLAG        15

struct component_data
{
   int sn;                     /* Primary OBJ */
   int asn;                    /* Alternate OBJ */
   int flags;                  /* Component flags */             
   int type;                   /* VNUM or OBJ Type for SN */
   int atype;                  /* VNUM or OBJ Type for ASN */
   sh_int value;               /* If this component affects quality, which value do you want to use? */
   /* Does this component add affects */
   sh_int transfer_value[6];   /* Transferring obj values */
   sh_int combined_value[6];   /* For combining obj values */
   CAFFECT * first_affect; 
   CAFFECT * last_affect;
};

#define WEAPON_LIST      0
#define SCHEMATIC_LIST   1

struct component_list
{
   sh_int type;                         /* What table it is from */
   sh_int gsn;                          /* Skill Number Used for Crafting */
   sh_int sn;                           /* Schematic/Weapon ID */
   OBJ_DATA *components[MAX_COMPONENT]; /* The object list */
   COMPONENT_DATA *data[MAX_COMPONENT]; /* Original component information */
   int    component_enabled;            /* Import from diagram data, overrides 
                                         * secret values */
   sh_int top_component;
   char name[MAX_INPUT_LENGTH];        /* User inputted name */
   char keywords[MAX_INPUT_LENGTH];
   OBJ_DATA *workspace;                 /* If they use a workspace */
};

struct weapon_data
{
   char          *name;
   /* Attack messages come with attack types; i.e. damtypes, and style selections.
    * Arrays are parallel, all must be done in sequential order to maintain
    * consistency. Therefore each attacktype must have a corresponding damtype and style.
    */
   char          *attackmsg[MAX_WEAPON_MSG];
   int            damtype[MAX_WEAPON_MSG];
   int            style[MAX_WEAPON_MSG]; 
   /* Belial suggested this to give a better range to those that have practiced. */
   sh_int         skill_req[MAX_WEAPON_MSG];
   /* Belial suggested these additions to promote more viable combination moves */
   sh_int         priority_req[MAX_WEAPON_MSG];
   sh_int         priority_shift[MAX_WEAPON_MSG];
   sh_int         balance_req[MAX_WEAPON_MSG];
   sh_int         balance_shift[MAX_WEAPON_MSG];
   sh_int         requires_ammo;
   sh_int         max_ammo;
   int            flags;
   /* For Engineering */
   /* If the quality of the component matters, then the weapon skill will determine which portion of it matters.
    * By default value0 is the quality indicator. In the case of multiple components in which quality matters for 
    * an average will be used. 
    */
   COMPONENT_DATA * components[MAX_COMPONENT]; /* What components are required to craft it by item type */
   sh_int           top_component;
   sh_int           weight_class;
   sh_int           precision_class;
   sh_int           vnum;          /* Default for weapons crafting */
   sh_int           timer;         /* Crafting timer */
   char           * lowdice;       /* Parseable format, for ranges of damages */       
   char           * highdice;      /* Parseable format, for ranges of damages */
   char           * hit_char;      /* Success message to crafter  */
   char           * hit_room;      /* Success message to room */
   char           * miss_char;     /* Failure message to crafter  */
   char           * miss_room;     /* Failure message to room */
   /* Using a dice format like this could feasibly allow for things like luck to play into weapon
    * damages, or a random result. I'm not sure if thats a good idea or not.
    * -Lajos
    */
   /* End Engineering */
   sh_int       type;
   sh_int       sn;
   sh_int       top_weapon_msg;
};

#define WEAPON_REQUIRES_AMMO BV00 /* Weapon uses ammunition */
#define WEAPON_CRAFTABLE     BV01 /* The weapon is engineerable */
#define WEAPON_TWOHANDED     BV02 /* The weapon is typically two-handed */
#define WEAPON_SNIPER        BV03 /* The weapon can qualify as a sniper rifle; ranged weapons only */
#define WEAPON_DUAL_WIELDED  BV04 /* Counts as two weapons for dual wield check*/
#define WEAPON_AUTOMATIC     BV05 /* Counted as automatic weapons for spray */
#define WEAPON_CLIP          BV06 /* Requires a clip, instead of raw ammo */
#define WEAPON_ENCUMBER_1    BV07 /* Encumbrance deals mv damage */
#define WEAPON_ENCUMBER_3    BV08 
#define WEAPON_ENCUMBER_5    BV09
#define WEAPON_WEAPONSMITH   BV10 /* Requires a Weaponsmith to craft*/
/* These Next two are largely for throwing daggers only */
#define WEAPON_DOUBLE_THROW  BV11 /* Throw strikes twice */
#define WEAPON_TRIPLE_THROW  BV12 /* Throw strikes three times */
#define WEAPON_MELEE         BV13
#define WEAPON_POISONABLE    BV14 
#define MAX_WEAPON_FLAG        15

#define SCHEMATIC_CRAFTABLE BV00  /* Is this schematic craftable to the public yet? */
#define SCHEMATIC_NO_RENAME BV01  /* This schematic cannot be renamed */
#define SCHEMATIC_SECRET    BV02  /* Schematic won't show at all */
#define SCHEMATIC_TAILOR    BV03  /* Requires a tailor to craft */
#define SCHEMATIC_VALUE0    BV04  /* Uses transferred value0 in dice formula for value0 as level modifier */
#define SCHEMATIC_VALUE1    BV05  /* Uses transferred value1 in dice formula for value1 as level modifier */
#define SCHEMATIC_VALUE2    BV06  /* Uses transferred value2 in dice formula for value2 as level modifier */
#define SCHEMATIC_VALUE3    BV07  /* Uses transferred value3 in dice formula for value3 as level modifier */
#define SCHEMATIC_VALUE4    BV08  /* Uses transferred value4 in dice formula for value4 as level modifier */
#define SCHEMATIC_VALUE5    BV09  /* Uses transferred value5 in dice formula for value5 as level modifier */

struct object_schematic
{
   char *name;                                        /* Name of schematic */
   COMPONENT_DATA * components[MAX_COMPONENT];        /* What components are required to craft it by item type */
   sh_int           top_component;                    
   int type;                                          /* What type of object this is */
   int sn;                                            /* Position in table */
   int vnum;                                          /* Prototype Vnum */
   int timer;                                         /* Crafting timer */
   int flags;                                         /* Schematic flags */
   char *value0_dice, *value1_dice, *value2_dice;     /* Object value dice */
   char *value3_dice, *value4_dice, *value5_dice;     /* Object value dice */
   char *hitchar, *hitroom, *misschar, *missroom;     /* Failure/Success messages */
   int wear_flags;                                    /* Where the object can be worn */
   int extra_flags;                                   /* Object extra flags, glow, hum, etc */
   int layer;                                         /* What layer the object is */
};


/*
 * Command logging types.
 */
typedef enum
{
  LOG_NORMAL, LOG_ALWAYS, LOG_NEVER, LOG_BUILD, LOG_HIGH, LOG_COMM, LOG_ALL
} log_types;

/*
 * Return types for move_char, damage, greet_trigger, etc, etc
 * Added by Thoric to get rid of bugs
 */
typedef enum
{
  rNONE, rCHAR_DIED, rVICT_DIED, rBOTH_DIED, rCHAR_QUIT, rVICT_QUIT,
  rBOTH_QUIT, rSPELL_FAILED, rOBJ_SCRAPPED, rOBJ_EATEN, rOBJ_EXPIRED,
  rOBJ_TIMER, rOBJ_SACCED, rOBJ_QUAFFED, rOBJ_USED, rOBJ_EXTRACTED,
  rOBJ_DRUNK, rCHAR_IMMUNE, rVICT_IMMUNE, rCHAR_AND_OBJ_EXTRACTED = 128,
  rERROR = 255
} ret_types;

/* Echo types for echo_to_all */
#define ECHOTAR_ALL  0
#define ECHOTAR_PC   1
#define ECHOTAR_IMM  2

/* defines for new do_who */
#define WT_MORTAL 0
#define WT_IMMO   4
#define WT_IMM    2
#define WT_AVATAR 1
#define WT_NEWBIE 3

/*
 * do_who output structure -- Narn
 */ 
struct who_data
{
  WHO_DATA *prev;
  WHO_DATA *next;
  char *text;
  int  type;
};

/*
 * Site ban structure.
 */
struct   ban_data
{
    BAN_DATA * next;
    BAN_DATA * prev;
    char *  name;
    int     level;
    char *  ban_time;
};


/*
 * Time and weather stuff.
 */
typedef enum
{
  SUN_DARK, SUN_RISE, SUN_LIGHT, SUN_SET
} sun_positions;

typedef enum
{
  SKY_CLOUDLESS, SKY_CLOUDY, SKY_RAINING, SKY_LIGHTNING
} sky_conditions;

struct   time_info_data
{
    int     minute;
    int     hour;
    int     day;
    int     month;
    int     year;
    int     sunlight;
};

void load_time( );
void save_time( );

struct hour_min_sec
{
  int hour;
  int min;
  int sec;
  int manual;
};

#define MAX_CLIMATE 5

struct	weather_data
{
/*    int			mmhg;
    int			change;
    int			sky;
    int			sunlight; */
    int 		temp;		/* temperature */
    int			precip;		/* precipitation */
    int			wind;		/* umm... wind */
    int			temp_vector;	/* vectors controlling */
    int			precip_vector;	/* rate of change */
    int			wind_vector;
    int			climate_temp;	/* climate of the area */
    int			climate_precip;
    int			climate_wind;
    NEIGHBOR_DATA *	first_neighbor;	/* areas which affect weather sys */
    NEIGHBOR_DATA *	last_neighbor;
    char *		echo;		/* echo string */
    int			echo_color;	/* color for the echo */
};

struct neighbor_data
{
    NEIGHBOR_DATA *next;
    NEIGHBOR_DATA *prev;
    char *name;
    AREA_DATA *address;
};

/*
 * Structure used to build wizlist
 */
struct   wizent
{
    WIZENT *      next;
    WIZENT *      last;
    char *     name;
    sh_int     level;
    char *     title;
};


/*
 * Connected state for a channel.
 */
typedef enum
{
  CON_PLAYING,    CON_GET_NAME,     CON_GET_OLD_PASSWORD,
  CON_CONFIRM_NEW_NAME, CON_GET_NEW_PASSWORD,   CON_CONFIRM_NEW_PASSWORD,
  CON_GET_NEW_SEX,   CON_READ_MOTD,
  CON_GET_NEW_RACE,  CON_GET_EMULATION,   CON_EDITING,
  CON_GET_WANT_RIPANSI, CON_TITLE,     CON_PRESS_ENTER,
  CON_WAIT_1,     CON_WAIT_2,    CON_WAIT_3,
  CON_ACCEPTED,         CON_GET_PKILL,    CON_READ_IMOTD,
  CON_GET_NEW_EMAIL,    CON_GET_MSP,            CON_GET_NEW_CLASS,
  CON_ROLL_STATS, CON_STATS_OK,     CON_COPYOVER_RECOVER,                 
  CON_SELF_DESTRUCT, CON_ACCOUNT_PAGE, CON_GET_NEW_PLAYER,
  CON_CONFIRM_NEW_PLAYER, CON_RACIAL_DOSSIER, CON_RACIAL_SKIN_TYPE,
  CON_RACIAL_SKIN_TONE, CON_RACIAL_EYE_COLOR, CON_RACIAL_HAIR_COLOR, 
  CON_RACIAL_NOSES, CON_RACIAL_EARS, CON_RACIAL_LIPS, CON_RACIAL_HEIGHT, CON_RACIAL_AGE,
  CON_CRAFTING, CON_SELECT_ALIGNMENT 
} connection_types;

/*
 * Character substates
 */
typedef enum
{
  SUB_NONE, SUB_PAUSE, SUB_PERSONAL_DESC, SUB_OBJ_SHORT, SUB_OBJ_LONG,
  SUB_OBJ_EXTRA, SUB_MOB_LONG, SUB_MOB_DESC, SUB_ROOM_DESC, SUB_ROOM_EXTRA,
  SUB_ROOM_EXIT_DESC, SUB_WRITING_NOTE, SUB_MPROG_EDIT, SUB_HELP_EDIT,
  SUB_WRITING_MAP, SUB_PERSONAL_BIO, SUB_REPEATCMD, SUB_RESTRICTED,
  SUB_DEITYDESC, SUB_SELF_DESTRUCT_1, SUB_SELF_DESTRUCT_2, SUB_RESISTING,
  SUB_CRAFTING_MENU, SUB_SELECT_WEAPON, SUB_SELECT_SCHEMATIC, SUB_SELECT_COMPONENTS,
  SUB_SELECT_NAME, SUB_SELECT_KEYWORDS, SUB_SELECT_CREATE, SUB_SELECT_ABORT, 
  SUB_SELECT_CREATE_DIAGRAM, SUB_SELECT_IMPORT_DIAGRAM, SUB_SELECT_IMPORT_WORKSPACE, 
  /* timer types ONLY below this point */
  SUB_TIMER_DO_ABORT = 128, SUB_TIMER_CANT_ABORT
} char_substates;

#define MAX_PLAYERS_PER_ACCOUNT 15
#define ACCOUNT_ADMIN           BV00
#define ACCOUNT_TELNET_GA       BV01
#define ACCOUNT_ANSI            BV02
#define ACCOUNT_SOUND           BV03
#define ACCOUNT_NEWBIE_BANNED   BV04
#define ACCOUNT_BANNED          BV05
#define ACCOUNT_SILENCED        BV06

bool load_player_account( DESCRIPTOR_DATA *d, char *argument );
void save_account ( ACCOUNT_DATA *account );
void update_account( CHAR_DATA *ch, ACCOUNT_DATA *account );
void splash_account_page( DESCRIPTOR_DATA *d );
void free_account ( ACCOUNT_DATA *account );
void unload_player( PLAYER_INFO *player );
void remove_player( ACCOUNT_DATA *account, char *name);
bool find_pfile( char *name );

struct   account_data
{
   PLAYER_INFO *player[MAX_PLAYERS_PER_ACCOUNT];
   char      *name;       /* Account name */
   char      *password;   /* Password */
   int        flags;      /* Flags, as needed */
   int        credits;    /* New version of QP. */
   sh_int     top_player;
};

struct   player_info
{
   char *name;
   int  level;
   int  class;
   int  subclass;
   CLAN_DATA *clan;
};

/*
 * Descriptor (channel) structure.
 */
struct   descriptor_data
{
    DESCRIPTOR_DATA *   next;
    DESCRIPTOR_DATA *   prev;
    DESCRIPTOR_DATA *   snoop_by;
    CHAR_DATA *      character;
    CHAR_DATA *      original;
    ACCOUNT_DATA *   account;
    char *     host;
    char *              hostip;
    int        port;
    int        descriptor;
    sh_int     connected;
    sh_int     idle;
    sh_int     lines;
    sh_int     scrlen;
    bool    fcommand;
    char    inbuf    [MAX_INBUF_SIZE];
    char    incomm      [MAX_INPUT_LENGTH];
    char    inlast      [MAX_INPUT_LENGTH];
    int        repeat;
    char *     outbuf;
    unsigned long outsize;
    int        outtop;
    char *     pagebuf;
    unsigned long pagesize;
    int        pagetop;
    char *     pagepoint;
    char    pagecmd;
    char    pagecolor;
    int        auth_inc;
    int        auth_state;
    char    abuf[ 256 ];
    int        auth_fd;
    char *     user;
    int     atimes;
    int        newstate;
    unsigned char prevcolor;
};



/*
 * Attribute bonus structures.
 */
struct   str_app_type
{
    sh_int  tohit;
    sh_int  todam;
    sh_int  carry;
    sh_int  wield;
};

struct   int_app_type
{
    sh_int  learn;
};

struct   wis_app_type
{
    sh_int  practice;
};

struct   dex_app_type
{
    sh_int  defensive;
};

struct   con_app_type
{
    sh_int  hitp;
    sh_int  shock;
};

struct   cha_app_type
{
    sh_int  charm;
};

struct  lck_app_type
{
    sh_int  luck;
};

struct  frc_app_type
{
    sh_int  force;
};

/* ability classes */

#define ABILITY_NONE    -1
#define COMBAT_ABILITY     0
#define PILOTING_ABILITY   1
#define ENGINEERING_ABILITY   2
#define HUNTING_ABILITY    3
#define SMUGGLING_ABILITY  4
#define LEADERSHIP_ABILITY 5
#define DIPLOMACY_ABILITY  6
#define MEDICAL_ABILITY    7
#define ESPIONAGE_ABILITY  8
#define FORCE_ABILITY      9
#define CONTROL_ABILITY    FORCE_ABILITY
#define ALTER_ABILITY      FORCE_ABILITY
#define SENSE_ABILITY      FORCE_ABILITY

#define CLASS_COMBAT      0
#define CLASS_PILOT       1
#define CLASS_ENGINEERING 2
#define CLASS_HUNTING     3
#define CLASS_SMUGGLING   4
#define CLASS_LEADERSHIP  5
#define CLASS_DIPLOMACY   6
#define CLASS_MEDICAL     7
#define CLASS_FORCE       8
#define CLASS_ESPIONAGE   9
#define CLASS_CHEMIST     10
#define CLASS_SCOUNDREL   11
#define CLASS_AMBASSADOR  12
#define CLASS_SCOUT       13
#define CLASS_SNITCH      14
#define CLASS_COMMANDO    15
#define CLASS_MAX         16

/* the races */
#define RACE_HUMAN       0
#define RACE_WOOKIEE     1
#define RACE_TWI_LEK     2
#define RACE_RODIAN      3
#define RACE_HUTT        4
#define RACE_MON_CALAMARI  5
#define RACE_NOGHRI      6
#define RACE_GAMORREAN   7
#define RACE_JAWA        8
#define RACE_ADARIAN            9
#define RACE_EWOK              10
#define RACE_VERPINE           11
#define RACE_DEFEL             12
#define RACE_TRANDOSHAN        13
#define RACE_CHADRA_FAN        14
#define RACE_QUARREN           15
#define RACE_DUINUOGWUIN       16  /* big mistake was causing mass chaos */
#define RACE_SPACEDRAGON       16 /* far easier to spell */
#define RACE_BITH              17
#define RACE_CHISS            18
#define RACE_DUG              19
#define RACE_ZABRAK           20
#define RACE_GUNGAN           21
#define RACE_NEMODIAN         22
#define RACE_SULLUSTAN        23
#define RACE_RYN              24
#define RACE_BOTHAN           25
#define RACE_DROID            26
#define RACE_ITHORIAN         27
#define RACE_GOTAL            28
#define RACE_UGNAUGHT         29
#define RACE_GAND             30
#define RACE_FALLEEN          31


/*
 * Languages -- Altrag
 */
#define LANG_BASIC      BV00  /* Human base language */
#define LANG_SHRIIWOOK     BV01  
#define LANG_TWI_LEK     BV02  
#define LANG_RODIAN      BV03  
#define LANG_HUTTESE        BV04  
#define LANG_MON_CALAMARI   BV05 
#define LANG_NOGHRI      BV06 
#define LANG_EWOK        BV07 
#define LANG_ITHORIAN    BV08 
#define LANG_GOTAL       BV09 
#define LANG_DEVARONIAN  BV10 
#define LANG_DROID       BV11 
#define LANG_SPIRITUAL   BV12 
#define LANG_MAGICAL     BV13 
#define LANG_GAMORREAN   BV14 
#define LANG_UGNAUGHT    BV15
#define LANG_GUNGAN      BV16
#define LANG_JAWA        BV17 
#define LANG_CLAN  BV18 
#define LANG_ADARIAN  BV19 
#define LANG_RADIO_WAVES  BV20
#define LANG_DEFEL       BV21
#define LANG_TRANDO  BV22
#define LANG_CHADRA_FAN  BV23
#define LANG_QUARREN     BV24
#define LANG_DUINUOGWUIN BV25
#define LANG_BINARY     BV26
#define LANG_BITH        BV27
#define LANG_DUG         BV28
#define LANG_SULLUSTAN   BV29
#define LANG_BOTHAN      BV30
#define LANG_GAND        BV31

#define LANG_UNKNOWN 0 /* Anything that doesnt fit a category */
#define VALID_LANGS    ( LANG_BASIC | LANG_SHRIIWOOK | LANG_TWI_LEK | LANG_RODIAN  \
             | LANG_HUTTESE | LANG_MON_CALAMARI | LANG_NOGHRI | LANG_GAMORREAN \
             | LANG_JAWA | LANG_ADARIAN | LANG_EWOK | LANG_RADIO_WAVES | LANG_DEFEL \
             | LANG_TRANDO | LANG_CHADRA_FAN | LANG_QUARREN | LANG_DUINUOGWUIN \
             | LANG_BINARY | LANG_BITH | LANG_GOTAL | LANG_ITHORIAN  \
             | LANG_GAND | LANG_DUG | LANG_UGNAUGHT | LANG_SULLUSTAN | LANG_BOTHAN \
             | LANG_GUNGAN)
/*  28 Languages */

/* QP Buy Costings */

#define RSHIP_COST      50
#define HUM_COST        1
#define GLOW_COST       1
#define FORCE_COST      1000
#define DAMCAP_COST     50
#define BRACER_COST     2500
#define RELIC_COST	10000
#define AMULET_COST     250
#define HP_COST         150
#define MANA_COST       150
#define MOVE_COST       150
#define OLD_COST        100
#define YOUTH_COST      100
#define STR_COST        100
#define INT_COST        100
#define WIS_COST        100
#define DEX_COST        100
#define CON_COST        250
#define CHA_COST        100
#define LCK_COST        250


/*
 * TO types for act.
 */
#define TO_ROOM          0
#define TO_NOTVICT       1
#define TO_VICT          2
#define TO_CHAR          3

/*
 * Real action "TYPES" for act.
 */
#define AT_BLACK      0
#define AT_BLOOD      1
#define AT_DGREEN           2
#define AT_ORANGE     3
#define AT_DBLUE      4
#define AT_PURPLE     5
#define AT_CYAN          6
#define AT_GREY          7
#define AT_DGREY      8
#define AT_RED        9
#define AT_GREEN     10
#define AT_YELLOW    11
#define AT_BLUE         12
#define AT_PINK         13
#define AT_LBLUE     14
#define AT_WHITE     15
#define AT_BLINK     16
#define AT_OOC       17
#define AT_OOC_REAL  AT_YELLOW
#define AT_PLAIN     AT_GREY
#define AT_ACTION    AT_GREY
#define AT_SAY       AT_LBLUE
#define AT_GOSSIP    AT_LBLUE
#define AT_YELL              AT_WHITE
#define AT_TELL         AT_BLUE
#define AT_HIT       AT_WHITE
#define AT_HITME     AT_YELLOW
#define AT_IMMORT    AT_WHITE
#define AT_AVATAR    AT_BLUE
#define AT_HURT         AT_RED
#define AT_FALLING      AT_WHITE + AT_BLINK
#define AT_DANGER    AT_RED + AT_BLINK
#define AT_MAGIC     AT_BLUE
#define AT_CONSIDER     AT_GREY
#define AT_REPORT    AT_GREY
#define AT_POISON    AT_GREEN
#define AT_SOCIAL    AT_CYAN
#define AT_DYING     AT_YELLOW
#define AT_DEAD         AT_RED
#define AT_SKILL     AT_GREEN
#define AT_CARNAGE      AT_BLOOD
#define AT_DAMAGE    AT_WHITE
#define AT_FLEE         AT_YELLOW
#define AT_RMNAME    AT_WHITE
#define AT_RMDESC    AT_GREY
#define AT_OBJECT    AT_PLAIN
#define AT_PERSON    AT_PINK
#define AT_LIST         AT_BLUE
#define AT_BYE       AT_GREEN
#define AT_GOLD         AT_YELLOW
#define AT_GTELL     AT_BLUE
#define AT_NOTE         AT_GREEN
#define AT_HUNGRY    AT_ORANGE
#define AT_THIRSTY      AT_BLUE
#define  AT_FIRE        AT_RED
#define AT_SOBER     AT_WHITE
#define AT_WEAROFF      AT_YELLOW
#define AT_EXITS     AT_WHITE
#define AT_SCORE     AT_LBLUE
#define AT_RESET     AT_DGREEN
#define AT_LOG       AT_PURPLE
#define AT_DIEMSG    AT_WHITE
#define AT_WARTALK         AT_RED
#define AT_SHIP            AT_PINK
#define AT_CLAN            AT_PINK

#define INIT_WEAPON_CONDITION    12
#define MAX_ITEM_IMPACT     30

/*
 * Help table types.
 */
struct   help_data
{
    HELP_DATA *   next;
    HELP_DATA * prev;
    sh_int  level;
    char *  keyword;
    char *  text;
};



/*
 * Shop types.
 */
#define MAX_TRADE  5

struct   shop_data
{
    SHOP_DATA *   next;       /* Next shop in list    */
    SHOP_DATA * prev;         /* Previous shop in list   */
    int     keeper;        /* Vnum of shop keeper mob */
    sh_int  buy_type [MAX_TRADE];   /* Item types shop will buy   */
    sh_int  profit_buy;    /* Cost multiplier for buying */
    sh_int  profit_sell;      /* Cost multiplier for selling   */
    sh_int  open_hour;     /* First opening hour      */
    sh_int  close_hour;    /* First closing hour      */
};

#define MAX_FIX      3
#define SHOP_FIX  1
#define SHOP_RECHARGE   2

struct   repairshop_data
{
    REPAIR_DATA * next;       /* Next shop in list    */
    REPAIR_DATA * prev;       /* Previous shop in list   */
    int       keeper;      /* Vnum of shop keeper mob */
    sh_int    fix_type [MAX_FIX];   /* Item types shop will fix   */
    sh_int    profit_fix;     /* Cost multiplier for fixing */
    sh_int    shop_type;      /* Repair shop type     */
    sh_int    open_hour;      /* First opening hour      */
    sh_int    close_hour;     /* First closing hour      */
};


/* Mob program structures */
struct  act_prog_data
{
    struct act_prog_data *next;
    void *vo;
};

struct   mob_prog_act_list
{
    MPROG_ACT_LIST * next;
    char *       buf;
    CHAR_DATA *      ch;
    OBJ_DATA *      obj;
    void *       vo;
};

struct   mob_prog_data
{
    MPROG_DATA * next;
    int      type;
    bool  triggered;
    int      resetdelay;
    char *   arglist;
    char *   comlist;
};

bool  MOBtrigger;

/* race dedicated stuff */
struct   race_type
{
    char    race_name   [16]; /* Race name         */
    int     affected;      /* Default affect bitvectors  */
    sh_int  str_plus;      /* Str bonus/penalty    */
    sh_int  dex_plus;      /* Dex      "        */
    sh_int  wis_plus;      /* Wis      "        */
    sh_int  int_plus;      /* Int      "        */
    sh_int  con_plus;      /* Con      "        */
    sh_int  cha_plus;      /* Cha      "        */
    sh_int  lck_plus;      /* Lck       "       */
    sh_int  frc_plus;      /* Frc       "       */
    sh_int      hit;
    sh_int      mana;
    sh_int      resist;
    sh_int      suscept;
    int     class_restriction;   /* Flags for illegal classes  */
    int         language;               /* Default racial language      */
};

#define ATTRIBUTE_STR  0
#define ATTRIBUTE_INT  1
#define ATTRIBUTE_WIS  2
#define ATTRIBUTE_DEX  3
#define ATTRIBUTE_CON  4
#define ATTRIBUTE_CHA  5
#define ATTRIBUTE_LCK  6
#define ATTRIBUTE_FRC  7
#define MAX_ATTRIBUTE  8 /* Number of attributes. */

#define MAX_ATTRIBUTE_SCORE 40

extern   char *  const              attribute_name [MAX_ATTRIBUTE];

extern RACE_DATA   *race_table   [MAX_RACE];
/* For gender reference in race data */
#define GENDER_NEUTRAL          BV00
#define GENDER_MALE             BV01
#define GENDER_FEMALE           BV02

void set_basic_racial_stats( CHAR_DATA *ch );

/* Consider adding in sentences for auto-descriptions.
 */
struct dossier_data
{
   char *description;
   bool  mutation;
   int   genders;
};

#define MAX_APPENDAGE 10

struct appendage_data
{
   char *description;
   int  location;
   int  genders;
};

#define MAX_SKIN_TYPE  20
#define MAX_SKIN_TONE  20
#define MAX_EYE_COLOR  20
#define MAX_HAIR_COLOR 20
#define MAX_EARS       20
#define MAX_NOSES      20
#define MAX_LIPS       20
#define MAX_DOSSIER    20

#define RACE_PLAYABLE   BV00 /* Player selectable */
#define RACE_BEASTIAL   BV01 /* Creature race */
#define RACE_RESTRICTED BV02 /* Playable race but no longer accepting people */
#define RACE_INSECTOID  BV03 /* Insectoid not humanoid features */
#define RACE_HAIRLESS   BV04 /* Race does not have hair */
#define RACE_EYELIDS    BV05 /* Race has eyelids */
#define RACE_EYEBROWS   BV06 /* Race has eyebrows */
#define RACE_NOFORCE    BV07 /* Race cannot obtain force */
#define RACE_MECHANICAL BV08 /* Race cannot eat/drink/take drugs */
#define RACE_LARGE      BV09
#define RACE_SMALL      BV10
#define RACE_HUGE       BV11 

struct race_data
{
   char  *name;                         /* The name of the race */
   sh_int sn;                           /* The serial number of the race */
   int    genders;                      /* Which genders the race can be */
   int    language;                     /* Default Language */
   sh_int att_bonuses[MAX_ATTRIBUTE];   /* Bonus or penalty to attribute */
   sh_int hit;
   sh_int mana;
   int    affected;
   int    immune;
   int    resist;
   int    suscept;
   int    flags;
   int    wearlocs;                     /* Restricted ones. */
   int    facial_hair;                  /* Based on gender */
   DOSSIER_DATA   *skin_type[MAX_SKIN_TYPE];
   DOSSIER_DATA   *skin_tone[MAX_SKIN_TONE];
   DOSSIER_DATA   *eye_color[MAX_EYE_COLOR];
   DOSSIER_DATA   *hair_color[MAX_HAIR_COLOR];
   DOSSIER_DATA   *noses[MAX_NOSES];
   DOSSIER_DATA   *ears[MAX_EARS];
   DOSSIER_DATA   *lips[MAX_LIPS];
   APPENDAGE_DATA *appendage[MAX_APPENDAGE];
   sh_int top_skin_type;
   sh_int top_skin_tone;
   sh_int top_eye_color;
   sh_int top_hair_color;
   sh_int top_nose;
   sh_int top_ears;
   sh_int top_lips;
   sh_int top_appendage;
   sh_int low_height;
   sh_int high_height;
   sh_int fingers;
   sh_int toes;
   sh_int eyes;
   sh_int numnoses;
   sh_int mouths;
   sh_int numears;
};

struct home_data
{
   HOME_DATA *next;
   HOME_DATA *prev;
   char *account;
   char *player;
   int firstroom;
   int lastroom;
   int idnum;
};

extern void sell_home( HOME_DATA *home );
extern void buy_home( CHAR_DATA *ch, HOME_DATA *home, char *title );
extern void fread_home_room( HOME_DATA *home, FILE *fp );
extern bool load_home( char *homefile );
extern void save_home_data( HOME_DATA *home );
extern bool valid_home( int vnum );
extern HOME_DATA *get_home_by_idnum( int id );
extern HOME_DATA *get_home_by_vnum( int vnum );
extern HOME_DATA *get_home_by_name( char *name );
extern void save_home_list( );
extern void save_all_homes( );
extern void save_home( CHAR_DATA *ch );
extern void load_homes( );
extern char *flag_genders( int bitvector );
extern void set_basic_racial_stats( CHAR_DATA *ch );

extern ROOM_INDEX_DATA *       room_index_hash         [MAX_KEY_HASH];
extern int home_num;

typedef enum {
CLAN_PLAIN, CLAN_CRIME, CLAN_GOV, CLAN_SUBCLAN, CLAN_MISC
} clan_types;

typedef enum {SHIP_CIVILIAN, SHIP_REPUBLIC, SHIP_IMPERIAL, MOB_SHIP} ship_types;
typedef enum {SHIP_DOCKED, SHIP_READY, SHIP_BUSY, SHIP_BUSY_2, SHIP_BUSY_3, SHIP_REFUEL,
              SHIP_LAUNCH, SHIP_LAUNCH_2, SHIP_LAND, SHIP_LAND_2, SHIP_HYPERSPACE,
              SHIP_DISABLED, SHIP_FLYING, SHIP_DOCK, SHIP_DOCK_2, SHIP_DOCK_3} ship_states;
//typedef enum {MISSILE_READY, MISSILE_FIRED, MISSILE_RELOAD, MISSILE_RELOAD_2, MISSILE_DAMAGED} missile_states;

/* As Defined by Arcturus, for multiple launchers. */
#define MISSILE_DAMAGED -1
#define MISSILE_READY    0

typedef enum {FIGHTER_SHIP, MIDSIZE_SHIP, FRIGATE_SHIP, CAPITAL_SHIP, 
SUPERCAPITAL_SHIP, SHIP_PLATFORM, SUBMERSIBLE, CLOUD_CAR, LAND_SPEEDER, 
WALKER } 
ship_classes;

#define MAX_SHIP_CLASS WALKER

typedef enum {CONCUSSION_MISSILE, PROTON_TORPEDO, HEAVY_ROCKET, HEAVY_BOMB} missile_types;

typedef enum { GROUP_CLAN, GROUP_COUNCIL, GROUP_GUILD } group_types;


#define LASER_DAMAGED     -26 /* Changed to -26 for overcharging, originally -1 */
#define LASER_READY       0

struct space_data
{
    SPACE_DATA * next;
    SPACE_DATA * prev;
    SHIP_DATA  * first_ship;
    SHIP_DATA  * last_ship;
    MISSILE_DATA  * first_missile;
    MISSILE_DATA  * last_missile;
    PLANET_DATA * first_planet;
    PLANET_DATA * last_planet;
    char       * filename;
    char       * name;
    char       * star1;
    char       * star2;
    char       * planet1;
    char       * planet2;
    char       * planet3;
    char       * location1a;
    char       * location2a;
    char       * location3a;
    char       * location1b;
    char       * location2b;
    char       * location3b;
    char       * location1c;
    char       * location2c;
    char       * location3c;
    int          xpos;
    int          ypos;
    int          s1x;
    int          s1y;
    int          s1z;
    int          s2x;
    int          s2y;
    int          s2z;
    int          doc1a;
    int          doc2a;
    int      doc3a;
    int          doc1b;
    int          doc2b;
    int      doc3b;
    int          doc1c;
    int          doc2c;
    int      doc3c;
    int          p1x;
    int          p1y;
    int          p1z;
    int          p2x;
    int          p2y;
    int          p2z;
    int          p3x;
    int          p3y;    
    int          p3z;
    int          gravitys1;
    int          gravitys2;
    int          gravityp1;
    int          gravityp2;
    int          gravityp3;
    int          p1_low;
    int          p1_high;
    int          p2_low;
    int          p2_high;
    int          p3_low;
    int          p3_high;
    int          crash;
};

struct  bounty_data
{
    BOUNTY_DATA * next;
    BOUNTY_DATA * prev;
    char *    target;
    long int      amount;
};

struct guard_data
{
    GUARD_DATA * next;
    GUARD_DATA * prev;
    GUARD_DATA * next_on_planet;
    GUARD_DATA * prev_on_planet;
    CHAR_DATA  * mob;
    ROOM_INDEX_DATA * reset_loc;
    PLANET_DATA * planet;
};

#define MAX_CARGO 99
#define CARGO_MAX MAX_CARGO
#define CARGO_NONE -1
#define AVG_PLANET_VALUE 500000 /* Average planet value, used in cargo pricing. -Arcturus */

extern CARGO_DATA *cargo_table[MAX_CARGO];
extern sh_int     top_cargo_sn;

struct  planet_data
{
    PLANET_DATA    * next;
    PLANET_DATA    * prev;
    PLANET_DATA    * next_in_system;
    PLANET_DATA    * prev_in_system;
    GUARD_DATA     * first_guard;
    GUARD_DATA     * last_guard;
    SPACE_DATA     * starsystem;
    AREA_DATA      * first_area;
    AREA_DATA      * last_area;
    char           * name;
    char           * filename;
    long             base_value;
    CLAN_DATA      * governed_by;
    int       population;
    bool         flags;
    float            pop_support;
    int              rcost   [CARGO_MAX];
    int              resource[CARGO_MAX];
    int              consumes[CARGO_MAX];
    int              produces[CARGO_MAX];

};

#define PLANET_NOCAPTURE  BV00

/* Politic States, by Arcturus */
#define POL_NEUTRAL    0 /* Neutral */
#define POL_UNFRIENDLY 1 /* Nearing War */
#define POL_FRIENDLY   2 /* Peaceful/Beneficial */
#define POL_ATWAR      3 /* At War */
#define POL_ALLY       4 /* Friendly, Ally */
#define POL_MAX        5 /* This just makes it easier to expand, if I have to. */

/* Rank Flags, By Arcturus */
#define RANK_LEADER       BV00
#define RANK_OFFICER      BV01
#define RANK_WITHDRAW     BV02
#define RANK_PILOT        BV03
#define RANK_CLANBUYSHIP  BV04
#define RANK_CLANSELLSHIP BV05
#define RANK_INDUCT       BV06
#define RANK_OUTCAST      BV07
#define RANK_PROMOTE      BV08
#define RANK_DEMOTE       BV09
#define RANK_EMPOWER      BV10
#define RANK_ROSTER       BV11
#define RANK_LOCKED       BV12
#define RANK_FLAGS        13

struct   rank_data
{
   CLAN_DATA *clan;
   sh_int sn;   /* sn in table */
   sh_int slot; /* Unchangeable SN */
   sh_int authority; /* Actual rank authority */
   char * name;  /* Name of rank */
   int    flags; /* Flags of rank */
   int    wage;  /* Wages of rank */
};

#define ADD_ROSTER    1
#define REMOVE_ROSTER 0

struct roster_data
{
   CLAN_DATA *clan;
   ROSTER_DATA *next_roster;
   ROSTER_DATA *prev_roster;
   char   *name;
   sh_int  rank;
   sh_int  sn;
};

struct   pol_data
{
    POL_DATA  *next_pol;
    POL_DATA  *prev_pol;
    CLAN_DATA *clan;
    sh_int    pol_state;
};

#define MAX_CLANRANK 20

struct   clan_data
{
    CLAN_DATA * next;      /* next clan in list       */
    CLAN_DATA * prev;      /* previous clan in list      */
    CLAN_DATA * next_subclan;
    CLAN_DATA * prev_subclan;
    CLAN_DATA * first_subclan;
    CLAN_DATA * last_subclan;
    CLAN_DATA * mainclan;
    POL_DATA  * next_pol;
    POL_DATA  * prev_pol;
    POL_DATA  * first_pol;
    POL_DATA  * last_pol;
    RANK_DATA * ranks[MAX_CLANRANK];
    ROSTER_DATA *first_roster;
    ROSTER_DATA *last_roster;
    ROSTER_DATA *next_roster;
    ROSTER_DATA *prev_roster;
    sh_int      top_rank;
    char *  filename;   /* Clan filename        */
    char *  name;    /* Clan name            */
    char *  description;   /* A brief description of the clan  */
    char *  leader;     /* Head clan leader        */
/*    char *  r1;
    char *  r2;
    char *  r3;
    char *  r4;
    char *  r5;
    char *  rl;
    char *  rf;
    char *  rs;
 */
    int     pkills;     /* Number of pkills on behalf of clan  */
    int     pdeaths; /* Number of pkills against clan */
    int     mkills;     /* Number of mkills on behalf of clan  */
    int     mdeaths; /* Number of clan deaths due to mobs   */
    sh_int  clan_type;  /* See clan type defines      */
    sh_int  members; /* Number of clan members     */
    int     board;      /* Vnum of clan board         */
    int     storeroom;  /* Vnum of clan's store room     */
    int     guard1;     /* Vnum of clan guard type 1     */
    int     guard2;     /* Vnum of clan guard type 2     */
    int         patrol1;        /* vnum of patrol */
    int         patrol2;   /* vnum of patrol */
    int         trooper1;  /* vnum of reinforcements */
    int         trooper2;  /* vnum of elite troopers */
    long int    funds;
    int         spacecraft;
    int     vehicles;
    int         jail;
    char      * tmpstr;
};

/* Arcturus's changeable cargo algorithm stuff. */
struct cargo_data
{
   char *name; /* Name of the material */
   int sn;     /* Cargo Serial Number */
   int value;  /* Base Cost of Cargo */
};

struct ship_data
{
    SHIP_DATA * next;
    SHIP_DATA * prev;
    SHIP_DATA * next_in_starsystem;
    SHIP_DATA * prev_in_starsystem;
    SHIP_DATA * next_in_room;
    SHIP_DATA * prev_in_room;
    SHIP_DATA * docked_ship;
    ROOM_INDEX_DATA *in_room;
    SPACE_DATA * starsystem;
    char *      filename;
    char *      name;
    char *      home;
    char *      description;
    char *      owner;
    char *      pilot;
    char *      copilot;
    char *      dest;
    sh_int      type;
    sh_int      class;
    sh_int      comm;
    sh_int      sensor;
    sh_int      astro_array;
    sh_int      hyperspeed;
    int         hyperdistance;
    sh_int      realspeed;
    sh_int      currspeed;
    sh_int      shipstate;
    sh_int      shipstate2; /* For Corrected Docking-Arcturus */
    sh_int      statet0;
    sh_int      statet1;
    sh_int      statet2;
    sh_int      ionstate;
    sh_int      missiletype;
    sh_int      missilestate;
    sh_int      torpedostate; /* Arcturus Code */
    sh_int      rocketstate; /* Arcturus Code */
    sh_int      mlaunchers; /* Arcturus Code */
    sh_int      tlaunchers; /* Arcturus Code */
    sh_int      rlaunchers; /* Arcturus Code */
    sh_int      missiles;
    sh_int      maxmissiles;
    sh_int      torpedos;
    sh_int      maxtorpedos;
    sh_int      rockets;
    sh_int      maxrockets;
    sh_int      lasers;
    sh_int      ions;
    sh_int      autocannon;
    sh_int      autodamage;
    sh_int      autoammo;
    sh_int      autoammomax;
    sh_int      tractorbeam;
    sh_int      manuever;
    sh_int      interdict;
    bool        interdictactive;
    bool        bayopen;
    sh_int      baystat;
    bool        hatchopen;
    bool        autorecharge;
    bool        autotrack;
    bool        autospeed;
    double      xyz_matrix[12];
    double      vx, vy, vz;
    double      hx, hy, hz;
    double      jx, jy, jz;
    int     module_vnum[MAX_MODULES];
    int     modules;
    int     laserdamage;
    int     maxarmor;
    int     armor;
    int     maxmodules;
    int         maxenergy;
    int         energy;
    int         shield;
    int         maxshield;
    int         hull;
    int         maxhull;
    int         cockpit;
    int         turret1;
    int         turret2;
    int         location;
    int         lastdoc;
    int         shipyard;
    int         entrance;
    int         hanger;
    int         dock;
    int         engineroom;
    int         firstroom;
    int         lastroom;
    int         navseat;
    int         pilotseat;
    int         coseat;
    int         gunseat;
    long        collision;
    SHIP_DATA  *target0;
    SHIP_DATA  *target1;
    SHIP_DATA  *target2;
    SPACE_DATA *currjump;
    sh_int      chaff;
    sh_int      maxchaff;
    bool        chaff_released;
    bool        autopilot;
    int		sdestnum;
    int         maxcargo;
    int         cargo;
    int         cargotype;
    int         flags; /* Arcturus Modification */
    sh_int      overdrive; /* Overdrive Node-Arcturus */
    sh_int      cloak; /* Cloaking Device-Arcturus */
};

struct missile_data
{
    MISSILE_DATA * next;
    MISSILE_DATA * prev;
    MISSILE_DATA * next_in_starsystem;
    MISSILE_DATA * prev_in_starsystem;
    SPACE_DATA * starsystem;
    SHIP_DATA * target;
    SHIP_DATA * fired_from;
    char      * fired_by;
    sh_int      missiletype;
    sh_int      age;
    int         speed;
    int         mx, my, mz;
};


struct tourney_data
{
    int    open;
    int    low_level;
    int    hi_level;
};

/*
 * Data structure for notes.
 */
struct   note_data
{
    NOTE_DATA *   next;
    NOTE_DATA * prev;
    char *  sender;
    char *  date;
    char *  to_list;
    char *  subject;
    int         voting;
    char *  yesvotes;
    char *  novotes;
    char *  abstentions;
    char *  text;
};

struct   board_data
{
    BOARD_DATA * next;        /* Next board in list         */
    BOARD_DATA * prev;        /* Previous board in list     */
    NOTE_DATA *  first_note;     /* First note on board        */
    NOTE_DATA *  last_note;      /* Last note on board         */
    char *   note_file;    /* Filename to save notes to     */
    char *   read_group;      /* Can restrict a board to a       */
    char *   post_group;      /* council, clan, guild etc        */
    char *   extra_readers;      /* Can give read rights to players */
    char *       extra_removers;        /* Can give remove rights to players */
    int      board_obj;    /* Vnum of board object       */
    sh_int   num_posts;    /* Number of notes on this board   */
    sh_int   min_read_level;  /* Minimum level to read a note     */
    sh_int   min_post_level;  /* Minimum level to post a note    */
    sh_int   min_remove_level;   /* Minimum level to remove a note  */
    sh_int   max_posts;    /* Maximum amount of notes allowed */
    int          type;                  /* Normal board or mail board? */
};


/*
 * An affect.
 */
struct   affect_data
{
    AFFECT_DATA * next;
    AFFECT_DATA * prev;
    sh_int     type;
    sh_int     duration;
    sh_int     location;
    int        modifier;
    int        bitvector;
};

struct caffect
{
   CAFFECT *next;
   CAFFECT *prev;
   sh_int   type;
   sh_int   location;
   char    *modifier;
};

/*
 * A SMAUG spell
 */
struct   smaug_affect
{
    SMAUG_AFF *      next;
    char *     duration;
    sh_int     location;
    char *     modifier;
    int        bitvector;
};


/***************************************************************************
 *                                                                         *
 *                   VALUES OF INTEREST TO AREA BUILDERS                   *
 *                   (Start of section ... start here)                     *
 *                                                                         *
 ***************************************************************************/

/*
 * Well known mob virtual numbers.
 * Defined in #MOBILES.
 */
#define MOB_VNUM_ANIMATED_CORPSE   5
#define MOB_VNUM_POLY_WOLF    10

#define MOB_VNUM_STORMTROOPER 20
#define MOB_VNUM_IMP_GUARD 21
#define MOB_VNUM_NR_GUARD  22
#define MOB_VNUM_NR_TROOPER   23
#define MOB_VNUM_MERCINARY 24
#define MOB_VNUM_BOUNCER   25
#define MOB_VNUM_ELITE     26
#define MOB_VNUM_SPECIAL   27
#define MOB_VNUM_PATROL    28
#define MOB_VNUM_EPATROL   29
#define MOB_VNUM_ELITE_NR  30

/* Extras by Arcturus */
#define MOB_VNUM_ESTORMTROOPER 35
#define MOB_VNUM_EIMP_GUARD    36
#define MOB_VNUM_ENR_GUARD     37
#define MOB_VNUM_ENR_TROOPER   38
#define MOB_VNUM_NR_PATROL     39
#define MOB_VNUM_NR_EPATROL    40
#define MOB_VNUM_IMP_PATROL    41
#define MOB_VNUM_IMP_EPATROL   42

#define MOB_VNUM_RI_GUARD      43
#define MOB_VNUM_RI_EGUARD     47
#define MOB_VNUM_RI_PATROL     45
#define MOB_VNUM_RI_EPATROL    48
#define MOB_VNUM_RI_TROOPER    44
#define MOB_VNUM_RI_ETROOPER   46

/*
 * ACT bits for mobs.
 * Used in #MOBILES.
 */
#define ACT_IS_NPC       BV00    /* Auto set for mobs */
#define ACT_SENTINEL     BV01    /* Stays in one room */
#define ACT_SCAVENGER       BV02    /* Picks up objects  */
#define ACT_AGGRESSIVE      BV05    /* Attacks PC's      */
#define ACT_STAY_AREA       BV06    /* Won't leave area  */
#define ACT_WIMPY     BV07    /* Flees when hurt   */
#define ACT_PET          BV08    /* Auto set for pets */
#define ACT_TRAIN     BV09    /* Can train PC's */
#define ACT_PRACTICE     BV10    /* Can practice PC's */
#define ACT_IMMORTAL     BV11    /* Cannot be killed  */
#define ACT_DEADLY       BV12    /* Will fight til they die  */
#define ACT_POLYSELF     BV13
#define ACT_META_AGGR       BV14    /* Extremely aggressive */
#define ACT_GUARDIAN     BV15    /* Protects master   */
#define ACT_RUNNING      BV16    /* Hunts quickly  */
#define ACT_NOWANDER     BV17    /* Doesn't wander */
#define ACT_MOUNTABLE       BV18    /* Can be mounted */
#define ACT_MOUNTED      BV19    /* Is mounted     */
#define ACT_SCHOLAR              BV20           /* Can teach languages  */
#define ACT_SECRETIVE       BV21    /* actions aren't seen  */
#define ACT_POLYMORPHED     BV22    /* Mob is a ch    */
#define ACT_MOBINVIS     BV23    /* Like wizinvis  */
#define ACT_NOASSIST     BV24    /* Doesn't assist mobs  */
#define ACT_NOKILL               BV25           /* Mob can't die */
#define ACT_DROID                BV26           /* mob is a droid */
#define ACT_NOCORPSE             BV27           
#define ACT_SNIPER               BV28
#define ACT_PROTOTYPE       BV30    /* A prototype mob   */
/* 20 acts */

/* bits for vip flags */

#define VIP_CORUSCANT           BV00
#define VIP_KASHYYYK             BV01
#define VIP_RYLOTH               BV02
#define VIP_RODIA                BV03
#define VIP_NAL_HUTTA           BV04
#define VIP_MON_CALAMARI         BV05
#define VIP_HONOGHR             BV06
#define VIP_GAMORR              BV07
#define VIP_TATOOINE            BV08
#define VIP_ADARI             BV09
#define VIP_BYSS     BV10
#define VIP_ENDOR    BV11
#define VIP_ROCHE    BV12
#define VIP_AF_EL    BV13
#define VIP_TRANDOSH    BV14
// #define VIP_BORG     BV15
#define VIP_NARSHADDA   BV15
#define VIP_BESPIN      BV16
#define VIP_HOSK      BV17
#define VIP_ASTROID      BV18
#define VIP_JAQUA      BV19
// #define VIP_MALL      BV20
#define VIP_XANTIC      BV21
// #define VIP_MYTUS      BV22
#define VIP_AJINA      BV23
// #define VIP_YAVINVI      BV24
#define VIP_YAVINIV      BV25
#define VIP_ZUMON      BV26
#define VIP_NEIMOIDIA    BV27
#define VIP_WAYLAND	BV28
#define VIP_CORELLIA    BV29

/* player wanted bits */

#define WANTED_MON_CALAMARI      VIP_MON_CALAMARI
#define WANTED_CORUSCANT      VIP_CORUSCANT
#define WANTED_ADARI       VIP_ADARI
#define WANTED_RODIA       VIP_RODIA
#define WANTED_RYLOTH      VIP_RYLOTH
#define WANTED_GAMORR      VIP_GAMORR
#define WANTED_TATOOINE    VIP_TATOOINE
#define WANTED_BYSS        VIP_BYSS
#define WANTED_NAL_HUTTA      VIP_NAL_HUTTA
#define WANTED_KASHYYYK    VIP_KASHYYYK
#define WANTED_HONOGHR     VIP_HONOGHR
#define WANTED_ENDOR    BV11
#define WANTED_ROCHE    BV12
#define WANTED_AF_EL    BV13
#define WANTED_TRANDOSH    BV14
// #define WANTED_BORG     BV15
#define WANTED_BESPIN           BV16
#define WANTED_HOSK           BV17
#define WANTED_ASTROID           BV18
#define WANTED_JAQUA           BV19
// #define WANTED_MALL           BV20
#define WANTED_XANTIC           BV21
// #define WANTED_MYTUS           BV22
#define WANTED_AJINA           BV23
// #define WANTED_YAVINVI           BV24
#define WANTED_YAVINIV           BV25
#define WANTED_ZUMON           BV26
#define WANTED_NEIMOIDIA		BV27
#define WANTED_WAYLAND		BV28
#define WANTED_CORELLIA		BV29

/*
 * Bits for 'affected_by'.
 * Used in #MOBILES.
 */
#define AFF_NONE                  0 
 
#define AFF_BLIND               BV00
#define AFF_INVISIBLE           BV01
#define AFF_DETECT_EVIL         BV02
#define AFF_DETECT_INVIS        BV03
#define AFF_DETECT_MAGIC        BV04
#define AFF_DETECT_HIDDEN       BV05
#define AFF_WEAKEN              BV06      
#define AFF_SANCTUARY           BV07
#define AFF_MASKED_AURA         BV08
#define AFF_INFRARED            BV09
#define AFF_TRACING             BV10
#define AFF_REGEN               BV11
#define AFF_POISON              BV12
#define AFF_PROTECT             BV13
#define AFF_PARALYSIS           BV14
#define AFF_SNEAK               BV15
#define AFF_HIDE                BV16
#define AFF_SLEEP               BV17
#define AFF_CHARM               BV18
#define AFF_FLYING              BV19
#define AFF_PASS_DOOR           BV20
#define AFF_FLOATING            BV21
#define AFF_TRUESIGHT           BV22
#define AFF_DETECTTRAPS         BV23
#define AFF_SCRYING             BV24
#define AFF_DIPIMMUNITY         BV25
#define AFF_SILVERTONGUE        BV26
#define AFF_SIT_AWARE           BV27    
#define AFF_WARD_MAGIC          BV28
#define AFF_WARD_DEATH          BV29
#define AFF_BERSERK             BV30
#define AFF_AQUA_BREATH         BV31

/*
 * Resistant Immune Susceptible flags
 */
#define RIS_FIRE       BV00
#define RIS_COLD       BV01
#define RIS_ELECTRICITY      BV02
#define RIS_ENERGY        BV03
#define RIS_BLUNT      BV04
#define RIS_PIERCE        BV05
#define RIS_SLASH      BV06
#define RIS_ACID       BV07
#define RIS_POISON        BV08
#define RIS_DRAIN      BV09
#define RIS_SLEEP      BV10
#define RIS_CHARM      BV11
#define RIS_HOLD       BV12
#define RIS_NONMAGIC      BV13
#define RIS_PLUS1      BV14
#define RIS_PLUS2      BV15
#define RIS_PLUS3      BV16
#define RIS_PLUS4      BV17
#define RIS_PLUS5      BV18
#define RIS_PLUS6      BV19
#define RIS_MAGIC      BV20
#define RIS_PARALYSIS        BV21
/* 21 RIS's*/

/* 
 * Attack types
 */
#define ATCK_BITE      BV00
#define ATCK_CLAWS        BV01
#define ATCK_TAIL      BV02
#define ATCK_STING        BV03
#define ATCK_PUNCH        BV04
#define ATCK_KICK      BV05
#define ATCK_TRIP      BV06
#define ATCK_BASH      BV07
#define ATCK_STUN      BV08
#define ATCK_GOUGE        BV09
#define ATCK_BACKSTAB        BV10
#define ATCK_CHEAP        BV11
#define ATCK_DRAIN        BV12
#define ATCK_FIREBREATH      BV13
#define ATCK_FROSTBREATH     BV14
#define ATCK_ACIDBREATH      BV15
#define ATCK_LIGHTNBREATH    BV16
#define ATCK_GASBREATH       BV17
#define ATCK_POISON       BV18
#define ATCK_NASTYPOISON     BV19
#define ATCK_GAZE      BV20
#define ATCK_BLINDNESS       BV21
#define ATCK_CAUSESERIOUS    BV22
#define ATCK_EARTHQUAKE      BV23
#define ATCK_CAUSECRITICAL   BV24
#define ATCK_CURSE        BV25
#define ATCK_FLAMESTRIKE     BV26
#define ATCK_HARM      BV27
#define ATCK_FIREBALL        BV28
#define ATCK_COLORSPRAY      BV29
#define ATCK_WEAKEN       BV30
#define ATCK_SPIRALBLAST     BV31
/* 32 USED! DO NOT ADD MORE! SB */

/*
 * Defense types
 */
#define DFND_PARRY        BV00
#define DFND_DODGE        BV01
#define DFND_HEAL      BV02
#define DFND_CURELIGHT       BV03
#define DFND_CURESERIOUS     BV04
#define DFND_CURECRITICAL    BV05
#define DFND_DISPELMAGIC     BV06
#define DFND_DISPELEVIL      BV07
#define DFND_SANCTUARY       BV08
#define DFND_FIRESHIELD      BV09
#define DFND_SHOCKSHIELD     BV10
#define DFND_SHIELD       BV11
#define DFND_BLESS        BV12
#define DFND_STONESKIN       BV13
#define DFND_TELEPORT        BV14
#define DFND_MONSUM1      BV15
#define DFND_MONSUM2      BV16
#define DFND_MONSUM3      BV17
#define DFND_MONSUM4      BV18
#define DFND_DISARM       BV19
#define DFND_ICESHIELD       BV20
#define DFND_GRIP      BV21
#define DFND_DUCK      BV22
/* 21 def's */

/*
 * Body parts
 */
#define PART_HEAD      BV00
#define PART_ARMS      BV01
#define PART_LEGS      BV02
#define PART_HEART        BV03
#define PART_BRAINS       BV04
#define PART_GUTS      BV05
#define PART_HANDS        BV06
#define PART_FEET      BV07
#define PART_FINGERS      BV08
#define PART_EAR       BV09
#define PART_EYE       BV10
#define PART_LONG_TONGUE     BV11
#define PART_EYESTALKS       BV12
#define PART_TENTACLES       BV13
#define PART_FINS      BV14
#define PART_WINGS        BV15
#define PART_TAIL      BV16
#define PART_SCALES       BV17
/* for combat */
#define PART_CLAWS        BV18
#define PART_FANGS        BV19
#define PART_HORNS        BV20
#define PART_TUSKS        BV21
#define PART_TAILATTACK      BV22
#define PART_SHARPSCALES     BV23
#define PART_BEAK      BV24

#define PART_HAUNCH       BV25
#define PART_HOOVES       BV26
#define PART_PAWS      BV27
#define PART_FORELEGS        BV28
#define PART_FEATHERS        BV29

/*
 * Autosave flags
 */
#define SV_DEATH       BV00
#define SV_KILL           BV01
#define SV_PASSCHG        BV02
#define SV_DROP           BV03
#define SV_PUT         BV04
#define SV_GIVE           BV05
#define SV_AUTO           BV06
#define SV_ZAPDROP        BV07
#define SV_AUCTION        BV08
#define SV_GET         BV09
#define SV_RECEIVE        BV10
#define SV_IDLE           BV11
#define SV_BACKUP      BV12

/*
 * Pipe flags
 */
#define PIPE_TAMPED       BV01
#define PIPE_LIT       BV02
#define PIPE_HOT       BV03
#define PIPE_DIRTY        BV04
#define PIPE_FILTHY       BV05
#define PIPE_GOINGOUT        BV06
#define PIPE_BURNT        BV07
#define PIPE_FULLOFASH       BV08

/*
 * Skill/Spell flags The minimum BV *MUST* be 11!
 */
#define SF_WATER       BV11
#define SF_EARTH       BV12
#define SF_AIR         BV13
#define SF_ASTRAL      BV14
#define SF_AREA           BV15  /* is an area spell      */
#define SF_DISTANT        BV16  /* affects something far away  */
#define SF_REVERSE        BV17
#define SF_SAVE_HALF_DAMAGE     BV18  /* save for half damage     */
#define SF_SAVE_NEGATES      BV19  /* save negates affect      */
#define SF_ACCUMULATIVE      BV20  /* is accumulative    */
#define SF_RECASTABLE        BV21  /* can be refreshed      */
#define SF_NOSCRIBE       BV22  /* cannot be scribed     */
#define SF_NOBREW      BV23  /* cannot be brewed      */
#define SF_GROUPSPELL        BV24  /* only affects group members  */
#define SF_OBJECT      BV25   /* directed at an object   */
#define SF_CHARACTER      BV26  /* directed at a character  */
#define SF_SECRETSKILL       BV27   /* hidden unless learned   */
#define SF_PKSENSITIVE       BV28   /* much harder for plr vs. plr   */
#define SF_STOPONFAIL        BV29   /* stops spell on first failure */
#define SF_POISONABLE        BV30   /* Poison bitches */

typedef enum { SS_NONE, SS_POISON_DEATH, SS_ROD_WANDS, SS_PARA_PETRI,
          SS_BREATH, SS_SPELL_STAFF } save_types;

#define ALL_BITS     INT_MAX
#define SDAM_MASK    ALL_BITS & ~(BV00 | BV01 | BV02)
#define SACT_MASK    ALL_BITS & ~(BV03 | BV04 | BV05)
#define SCLA_MASK    ALL_BITS & ~(BV06 | BV07 | BV08)
#define SPOW_MASK    ALL_BITS & ~(BV09 | BV10)

typedef enum { SD_NONE, SD_FIRE, SD_COLD, SD_ELECTRICITY, SD_ENERGY, SD_ACID,
          SD_POISON, SD_DRAIN } spell_dam_types;

typedef enum { SA_NONE, SA_CREATE, SA_DESTROY, SA_RESIST, SA_SUSCEPT,
          SA_DIVINATE, SA_OBSCURE, SA_CHANGE } spell_act_types;

typedef enum { SP_NONE, SP_MINOR, SP_GREATER, SP_MAJOR } spell_power_types;

typedef enum { SC_NONE, SC_LUNAR, SC_SOLAR, SC_TRAVEL, SC_SUMMON,
          SC_LIFE, SC_DEATH, SC_ILLUSION } spell_class_types;

/*
 * Sex.
 * Used in #MOBILES.
 */
typedef enum { SEX_NEUTRAL, SEX_MALE, SEX_FEMALE } sex_types;

typedef enum {
  TRAP_TYPE_POISON_GAS = 1, TRAP_TYPE_POISON_DART,    TRAP_TYPE_POISON_NEEDLE,
  TRAP_TYPE_POISON_DAGGER,  TRAP_TYPE_POISON_ARROW,   TRAP_TYPE_BLINDNESS_GAS,
  TRAP_TYPE_SLEEPING_GAS,   TRAP_TYPE_FLAME,       TRAP_TYPE_EXPLOSION,
  TRAP_TYPE_ACID_SPRAY,     TRAP_TYPE_ELECTRIC_SHOCK, TRAP_TYPE_BLADE,
  TRAP_TYPE_SEX_CHANGE,     TRAP_TYPE_EXPLOSIVE,   TRAP_TYPE_MEDICINE } trap_types;

#define MAX_TRAPTYPE       TRAP_TYPE_MEDICINE

typedef enum {
 TRAP_MECHANISM_TRIPWIRE=0, TRAP_MECHANISM_MOTION, TRAP_MECHANISM_HEAT, TRAP_MECHANISM_SOUND, 
 TRAP_MECHANISM_PRESSURE
} trap_mechanisms;

#define MAX_TRAP_MECHANISM TRAP_MECHANISM_PRESSURE

#define TRAP_ROOM             BV00
#define TRAP_OBJ              BV01
#define TRAP_ENTER_ROOM       BV02
#define TRAP_LEAVE_ROOM       BV03
#define TRAP_OPEN       BV04 
#define TRAP_CLOSE         BV05
#define TRAP_GET        BV06
#define TRAP_PUT        BV07
#define TRAP_PICK       BV08
#define TRAP_UNLOCK        BV09
#define TRAP_N          BV10
#define TRAP_S          BV11 
#define TRAP_E                BV12
#define TRAP_W                BV13
#define TRAP_U                BV14
#define TRAP_D                BV15
#define TRAP_EXAMINE       BV16
#define TRAP_NE            BV17
#define TRAP_NW            BV18
#define TRAP_SE            BV19
#define TRAP_SW            BV20

/*
 * Well known object virtual numbers.
 * Defined in #OBJECTS.
 */
#define OBJ_VNUM_MONEY_ONE       2
#define OBJ_VNUM_MONEY_SOME         3

#define OBJ_VNUM_DROID_CORPSE        9
#define OBJ_VNUM_CORPSE_NPC        10
#define OBJ_VNUM_CORPSE_PC      11
#define OBJ_VNUM_SEVERED_HEAD   12
#define OBJ_VNUM_TORN_HEART     13
#define OBJ_VNUM_SLICED_ARM     14
#define OBJ_VNUM_SLICED_LEG     15
#define OBJ_VNUM_SPILLED_GUTS   16
#define OBJ_VNUM_BLOOD          17
#define OBJ_VNUM_BLOODSTAIN     18
#define OBJ_VNUM_SCRAPS         19

#define OBJ_VNUM_MUSHROOM       20
#define OBJ_VNUM_LIGHT_BALL     21
#define OBJ_VNUM_SPRING         22

#define OBJ_VNUM_SLICE          24
#define OBJ_VNUM_SHOPPING_BAG   25
#define OBJ_VNUM_BUTT           26

#define OBJ_VNUM_PUDDLE         28

#define OBJ_VNUM_FIRE           30
#define OBJ_VNUM_TRAP           31
#define OBJ_VNUM_PORTAL         32

#define OBJ_VNUM_BLACK_POWDER        33
#define OBJ_VNUM_SCROLL_SCRIBING     34
#define OBJ_VNUM_FLASK_BREWING       35
#define OBJ_VNUM_NOTE                36

/* Academy eq/ Old SWR stuff or maybe SMAUG? */
#define OBJ_VNUM_SCHOOL_MACE       10315
#define OBJ_VNUM_SCHOOL_DAGGER     10312
#define OBJ_VNUM_SCHOOL_SWORD      10313
/*
#define OBJ_VNUM_SCHOOL_VEST       10308
 */
#define OBJ_VNUM_SCHOOL_SHIELD     10310
#define OBJ_VNUM_SCHOOL_BANNER     10311
#define OBJ_VNUM_SCHOOL_DIPLOMA    10321

/* Old non-spawned academy eq */
#define OBJ_VNUM_SCHOOL_HELMET    10360
#define OBJ_VNUM_SCHOOL_BOOTS     10354
#define OBJ_VNUM_SCHOOL_PANTS     10357
#define OBJ_VNUM_SCHOOL_ESHIELD   10352
#define OBJ_VNUM_SCHOOL_WRIST     10351
#define OBJ_VNUM_SCHOOL_GLOVES    10356
#define OBJ_VNUM_SCHOOL_BELT      10355
#define OBJ_VNUM_SCHOOL_BACKPACK  10353
#define OBJ_VNUM_SCHOOL_RING      10358
#define OBJ_VNUM_SCHOOL_VEST      10359 

#define OBJ_VNUM_BLASTECH_E11     50

/*
 * Item types.
 * Used in #OBJECTS.
 */
typedef enum
{
  ITEM_NONE, ITEM_LIGHT, ITEM_SCROLL, ITEM_WAND, ITEM_STAFF, ITEM_WEAPON,
  ITEM_FIREWEAPON, ITEM_MISSILE, ITEM_TREASURE, ITEM_ARMOR, ITEM_POTION,
  ITEM_WORN, ITEM_FURNITURE, ITEM_TRASH, ITEM_OLDTRAP, ITEM_CONTAINER,
  ITEM_NOTE, ITEM_DRINK_CON, ITEM_KEY, ITEM_FOOD, ITEM_MONEY, ITEM_PEN,
  ITEM_BOAT, ITEM_CORPSE_NPC, ITEM_CORPSE_PC, ITEM_FOUNTAIN, ITEM_PILL,
  ITEM_BLOOD, ITEM_BLOODSTAIN, ITEM_SCRAPS, ITEM_PIPE, ITEM_HERB_CON,
  ITEM_HERB, ITEM_INCENSE, ITEM_FIRE, ITEM_BOOK, ITEM_SWITCH, ITEM_LEVER,
  ITEM_PULLCHAIN, ITEM_BUTTON, ITEM_DIAL, ITEM_RUNE, ITEM_RUNEPOUCH,
  ITEM_MATCH, ITEM_TRAP, ITEM_MAP, ITEM_PORTAL, ITEM_PAPER,
  ITEM_TINDER, ITEM_LOCKPICK, ITEM_SPIKE, ITEM_DISEASE, ITEM_OIL, ITEM_FUEL,
  ITEM_SHORT_BOW, ITEM_LONG_BOW, ITEM_CROSSBOW, ITEM_AMMO, ITEM_QUIVER,
  ITEM_SHOVEL, ITEM_SALVE, ITEM_RAWSPICE, ITEM_LENS, ITEM_CRYSTAL, ITEM_DURAPLAST,
  ITEM_BATTERY, ITEM_TOOLKIT, ITEM_DURASTEEL, ITEM_OVEN, ITEM_MIRROR,
  ITEM_CIRCUIT, ITEM_SUPERCONDUCTOR, ITEM_COMLINK, ITEM_MEDPAC, ITEM_FABRIC,
  ITEM_RARE_METAL, ITEM_MAGNET, ITEM_THREAD, ITEM_SPICE, ITEM_SMUT, ITEM_DEVICE, ITEM_SPACECRAFT,
  ITEM_GRENADE, ITEM_LANDMINE, ITEM_GOVERNMENT, ITEM_DROID_CORPSE, 
  ITEM_BOLT, ITEM_CHEMICAL, ITEM_FIGHTERCOMP, ITEM_MIDCOMP, 
  ITEM_CAPITALCOMP, ITEM_PIECE, ITEM_SLUGAMMO, ITEM_INOCULATOR, 
  ITEM_SCALPEL, ITEM_FRIGATECOMP, ITEM_SCAPITALCOMP, ITEM_MEDICINE, ITEM_SHOT, ITEM_ELIXIR,
  ITEM_CARMOR, ITEM_FUELCELL, ITEM_TIMBER, ITEM_KEYRING, ITEM_HOLSTER, 
  ITEM_CIGAR, ITEM_ZIGZAG, ITEM_BUTT, ITEM_REPAIRKIT, ITEM_PUDDLE, ITEM_DEFIBULATOR,
  ITEM_DART, ITEM_BLOWDART, ITEM_BLOWGUN, ITEM_DETONATOR, ITEM_MAGAZINE, ITEM_FLECHETTE,
  ITEM_SPEED_LOADER, ITEM_GRENADE_LAUNCHER, ITEM_TRAP_KIT, ITEM_WORKSPACE, ITEM_DIAGRAM,
  ITEM_ROCK, ITEM_ORE, ITEM_RESIN, ITEM_CHIP
} item_types;


#define MAX_ITEM_TYPE           ITEM_CHIP
/*
 * Extra flags.
 * Used in #OBJECTS.
 */
#define ITEM_GLOW    BV00
#define ITEM_HUM     BV01
#define ITEM_TWO_HANDED    BV02
#define ITEM_HUTT_SIZE     BV03
#define ITEM_CONTRABAND    BV04
#define ITEM_INVIS      BV05
#define ITEM_MAGIC      BV06
#define ITEM_NODROP     BV07
#define ITEM_BLESS      BV08
#define ITEM_ANTI_GOOD     BV09
#define ITEM_ANTI_EVIL     BV10
#define ITEM_ANTI_NEUTRAL  BV11
#define ITEM_NOREMOVE      BV12
#define ITEM_INVENTORY     BV13
/* I don't really understand the theory behind these anti-soldier, anti-thief flags.
 * Feel free to replace them as better ideas come along.
 * - Lajos
#define ITEM_ANTI_SOLDIER  BV14
#define ITEM_ANTI_THIEF         BV15
 */
#define ITEM_EXPOSED       BV14 /* Used to expose the armor worn below it */
#define ITEM_RECHARGE      BV15 /* Keeps glowrods from going out, can cause weapons to slowly recharge themselves. */
/*
#define ITEM_ANTI_HUNTER   BV16
 */
#define ITEM_DROID         BV16
#define ITEM_ANTI_JEDI     BV17
#define ITEM_SMALL_SIZE    BV18
#define ITEM_LARGE_SIZE    BV19
#define ITEM_STOLEN        BV20
#define ITEM_AUTOMATIC     BV21
#define ITEM_RELIC	   BV22
#define ITEM_ANTI_SITH     BV23
#define ITEM_ANTI_PILOT         BV24
#define ITEM_HIDDEN     BV25
#define ITEM_POISONED      BV26
#define ITEM_COVERING      BV27
#define ITEM_DEATHROT      BV28
#define ITEM_BURRIED    BV29  /* item is underground */
#define ITEM_PROTOTYPE     BV30
#define ITEM_HUMAN_SIZE         BV31

/* Magic flags - extra extra_flags for objects that are used in spells */
#define ITEM_RETURNING     BV00
#define ITEM_BACKSTABBER   BV01
#define ITEM_BANE    BV02
#define ITEM_LOYAL      BV03
#define ITEM_HASTE      BV04
#define ITEM_DRAIN      BV05
#define ITEM_LIGHTNING_BLADE     BV06

/* Blaster settings - only saves on characters */
#define BLASTER_NORMAL          0
#define BLASTER_HALF    2
#define BLASTER_FULL            5
#define BLASTER_LOW     1  
#define  BLASTER_STUN      3
#define BLASTER_HIGH            4


/* Style Types */
#define STYLE_STANDARD		0
#define STYLE_EVASIVE		1
#define STYLE_DEFENSIVE		2
#define STYLE_OFFENSIVE		3
#define STYLE_AGRESSIVE		4

/* Weapon Types */

#define WEAPON_NONE         0
#define WEAPON_VIBRO_AXE    1
#define WEAPON_VIBRO_BLADE  2
#define WEAPON_LIGHTSABER   3
#define WEAPON_WHIP         4
#define WEAPON_SLUGTHROWER  5
#define WEAPON_BLASTER      6
#define WEAPON_FLAMETHROWER 7
#define WEAPON_BLUDGEON     8
#define WEAPON_BOWCASTER    9
#define WEAPON_SWORD        10
#define WEAPON_FORCE_PIKE   11
#define WEAPON_VIBRO_SWORD  12
#define WEAPON_AXE          13
#define WEAPON_FLECHETTE    14
#define WEAPON_IMPROVISED   15
#define WEAPON_MAX          16
/*Cargo Types */

/* Lever/dial/switch/button/pullchain flags */
#define TRIG_UP         BV00
#define TRIG_UNLOCK     BV01
#define TRIG_LOCK    BV02
#define TRIG_D_NORTH    BV03
#define TRIG_D_SOUTH    BV04
#define TRIG_D_EAST     BV05
#define TRIG_D_WEST     BV06
#define TRIG_D_UP    BV07
#define TRIG_D_DOWN     BV08
#define TRIG_DOOR    BV09
#define TRIG_CONTAINER     BV10
#define TRIG_OPEN    BV11
#define TRIG_CLOSE      BV12
#define TRIG_PASSAGE    BV13
#define TRIG_OLOAD      BV14
#define TRIG_MLOAD      BV15
#define TRIG_TELEPORT      BV16
#define TRIG_TELEPORTALL   BV17
#define TRIG_TELEPORTPLUS  BV18
#define TRIG_DEATH      BV19
#define TRIG_CAST    BV20
#define TRIG_FAKEBLADE     BV21
#define TRIG_RAND4      BV22
#define TRIG_RAND6      BV23
#define TRIG_TRAPDOOR      BV24
#define TRIG_ANOTHEROOM    BV25
#define TRIG_USEDIAL    BV26
#define TRIG_ABSOLUTEVNUM  BV27
#define TRIG_SHOWROOMDESC  BV28
#define TRIG_AUTORETURN    BV29

#define TELE_SHOWDESC      BV00
#define TELE_TRANSALL      BV01
#define TELE_TRANSALLPLUS  BV02

/* drug types */
#define SPICE_GLITTERSTIM        0
#define SPICE_CARSANUM           1
#define SPICE_RYLL               2
#define SPICE_ANDRIS             3
#define SPICE_WEED       4
#define SPICE_OPIUM      5
#define SPICE_SPEED      6
#define SPICE_SHROOMS       7
#define SPICE_STEROIDS      8
#define SPICE_EXTACY     9
#define SPICE_SPACECOKE 10

/* crystal types */
#define GEM_NON_ADEGEN          0
#define GEM_KATHRACITE     1
#define GEM_RELACITE    2
#define GEM_DANITE      3
#define GEM_MEPHITE     4
#define GEM_PONITE      5
#define GEM_ILLUM               6
#define GEM_CORUSCA             7

/*
 * Wear flags.
 * Used in #OBJECTS.
 */
#define ITEM_TAKE    BV00
#define ITEM_WEAR_FINGER   BV01
#define ITEM_WEAR_NECK     BV02
#define ITEM_WEAR_BODY     BV03
#define ITEM_WEAR_HEAD     BV04
#define ITEM_WEAR_LEGS     BV05
#define ITEM_WEAR_FEET     BV06
#define ITEM_WEAR_HANDS    BV07
#define ITEM_WEAR_ARMS     BV08
#define ITEM_WEAR_SHIELD   BV09
#define ITEM_WEAR_ABOUT    BV10
#define ITEM_WEAR_WAIST    BV11
#define ITEM_WEAR_WRIST    BV12
#define ITEM_WIELD      BV13
#define ITEM_HOLD    BV14
#define ITEM_DUAL_WIELD    BV15
#define ITEM_WEAR_EARS     BV16
#define ITEM_WEAR_EYES     BV17
#define ITEM_MISSILE_WIELD BV18
//#define ITEM_WEAR_HOLSTER BV19
#define ITEM_WEAR_TRINKET  BV19
#define ITEM_WEAR_DATAJACK BV20

/*
 * Apply types (for affects).
 * Used in #OBJECTS.
 */
typedef enum
{
  APPLY_NONE, APPLY_STR, APPLY_DEX, APPLY_INT, APPLY_WIS, APPLY_CON,
  APPLY_SEX, APPLY_NULL , APPLY_LEVEL, APPLY_AGE, APPLY_HEIGHT, APPLY_WEIGHT,
  APPLY_MANA, APPLY_HIT, APPLY_MOVE, APPLY_GOLD, APPLY_EXP, APPLY_AC,
  APPLY_HITROLL, APPLY_DAMROLL, APPLY_SAVING_POISON, APPLY_SAVING_ROD,
  APPLY_SAVING_PARA, APPLY_SAVING_BREATH, APPLY_SAVING_SPELL, APPLY_CHA,
  APPLY_AFFECT, APPLY_RESISTANT, APPLY_IMMUNE, APPLY_SUSCEPTIBLE,
  APPLY_WEAPONSPELL, APPLY_LCK, APPLY_BACKSTAB, APPLY_PICK, APPLY_TRACK,
  APPLY_STEAL, APPLY_SNEAK, APPLY_HIDE, APPLY_PALM, APPLY_DETRAP, APPLY_DODGE,
  APPLY_PEEK, APPLY_SCAN, APPLY_GOUGE, APPLY_SEARCH, APPLY_MOUNT, APPLY_DISARM,
  APPLY_KICK, APPLY_PARRY, APPLY_BASH, APPLY_STUN, APPLY_PUNCH, APPLY_CLIMB,
  APPLY_GRIP, APPLY_SCRIBE, APPLY_BREW, APPLY_WEARSPELL, APPLY_REMOVESPELL,
  APPLY_EMOTION, APPLY_MENTALSTATE, APPLY_STRIPSN, APPLY_REMOVE, APPLY_DIG,
  APPLY_FULL, APPLY_THIRST, APPLY_DRUNK, APPLY_BLOOD,
  APPLY_HYPERSPEED, APPLY_REALSPEED, APPLY_LASERS, APPLY_MAXSHIELD, APPLY_MAXENERGY,APPLY_MAXMISSILES, APPLY_MAXROCKETS, APPLY_MAXTORPEDOS, APPLY_TRACTORBEAM, APPLY_COMM,APPLY_SENSOR, APPLY_ASTRO_ARRAY, APPLY_CHAFF, APPLY_MANUEVER, APPLY_LASERDAMAGE, APPLY_SALVO, 
  APPLY_DAMAGE_RESISTANCE, APPLY_MAGIC_RESISTANCE,  APPLY_NUM_ATTACKS, APPLY_ATTACK_SPEED, 
  APPLY_VIBRO, APPLY_BLASTERS, APPLY_SWORDS, APPLY_LIGHTSABERS, APPLY_UNARMED, 
  APPLY_DAMCAP, APPLY_NEGOTIATE, APPLY_SNIPERWEAPON, APPLY_EVADE, APPLY_LEECH,
  APPLY_IONS, APPLY_ENGINE, APPLY_GENERATOR, APPLY_HASSEMBLY, APPLY_OVERDRIVE,
  APPLY_LASERBATTERY, APPLY_ARMOR, APPLY_CARGO, APPLY_MLAUNCHER, APPLY_TLAUNCHER,
  APPLY_RLAUNCHER, APPLY_SIMULATOR, APPLY_WHIPS, APPLY_BLUDGEONS, APPLY_CLOAK,
  APPLY_AXES, APPLY_FLAMETHROWERS, APPLY_BOWCASTERS, APPLY_SLUGTHROWERS, APPLY_FORCEPIKES, 
  APPLY_PICKSHIPLOCK, APPLY_TUCK, APPLY_ITEM_SKILL, MAX_APPLY_TYPE
} apply_types;

#define REVERSE_APPLY         1000

/*
 * Values for containers (value[1]).
 * Used in #OBJECTS.
 */
#define CONT_CLOSEABLE           1
#define CONT_PICKPROOF           2
#define CONT_CLOSED           4
#define CONT_LOCKED           8

/*
 * Sitting/Standing/Sleeping/Sitting on/in/at Objects - Xerves
 * Used for furniture (value[2]) in the #OBJECTS Section
 */
#define SIT_ON     BV00
#define SIT_IN     BV01
#define SIT_AT     BV02

#define STAND_ON   BV03
#define STAND_IN   BV04
#define STAND_AT   BV05

#define SLEEP_ON   BV06
#define SLEEP_IN   BV07
#define SLEEP_AT   BV08

#define REST_ON     BV09
#define REST_IN     BV10
#define REST_AT     BV11

/*
 * Well known room virtual numbers.
 * Defined in #ROOMS.
 */
#define ROOM_VNUM_LIMBO          2
#define ROOM_VNUM_POLY           3
#define ROOM_VNUM_CHAT       32144
#define ROOM_VNUM_TEMPLE       300
#define ROOM_VNUM_ALTAR      32144 
#define ROOM_VNUM_SCHOOL     11000
#define ROOM_AUTH_START      11000
#define ROOM_NEWBIE_HOTEL    11008
#define ROOM_START_IMMORTAL         100
#define ROOM_LIMBO_SHIPYARD          45
#define ROOM_STARSHIP_GRAVEYARD       5
#define ROOM_DEFAULT_CRASH        28025

#define ROOM_PLUOGUS_QUIT         32148

#define ROOM_SHUTTLE_BUS           32140  /*PLUOGUS*/
#define ROOM_SHUTTLE_BUS_2         32410  /*TOCCA*/

#define ROOM_CORUSCANT_SHUTTLE     199
#define ROOM_SENATE_SHUTTLE      10197
#define ROOM_CORUSCANT_TURBOCAR    226  

/*
 * Room flags.           Holy cow!  Talked about stripped away..
 * Used in #ROOMS.       Those merc guys know how to strip code down.
 *        Lets put it all back... ;)
 */

#define ROOM_DARK    BV00
/* BV01 now reserved for track  BV01  and hunt */
#define ROOM_NO_MOB     BV02
#define ROOM_INDOORS    BV03
#define ROOM_CAN_LAND      BV04
#define ROOM_CAN_FLY    BV05
#define ROOM_NO_DRIVING    BV06  
#define ROOM_NO_MAGIC      BV07
#define ROOM_BANK    BV08
#define ROOM_PRIVATE    BV09
#define ROOM_SAFE    BV10
#define ROOM_DONATION      BV11
#define ROOM_FOG           BV12
#define ROOM_NO_RECALL     BV13
#define ROOM_NODROPALL     BV14
#define ROOM_PET_SHOP      BV15
#define ROOM_SILENCE    BV16
#define ROOM_LOGSPEECH     BV17
#define ROOM_NODROP     BV18
#define ROOM_CLANSTOREROOM BV19
#define ROOM_PLR_HOME      BV20
#define ROOM_EMPTY_HOME    BV21
#define ROOM_TELEPORT      BV22
#define ROOM_HOTEL         BV23
#define ROOM_NOFLOOR    BV24
#define ROOM_REFINERY           BV25
#define ROOM_FACTORY            BV26
#define ROOM_R_RECRUIT          BV27
#define ROOM_E_RECRUIT          BV28
#define ROOM_SPACECRAFT         BV29
#define ROOM_PROTOTYPE        BV30
#define ROOM_IMPORT            BV31

/*
 * Directions.
 * Used in #ROOMS.
 */
typedef enum
{
  DIR_NORTH, DIR_EAST, DIR_SOUTH, DIR_WEST, DIR_UP, DIR_DOWN,
  DIR_NORTHEAST, DIR_NORTHWEST, DIR_SOUTHEAST, DIR_SOUTHWEST, DIR_SOMEWHERE
} dir_types;

#define MAX_DIR         DIR_SOUTHWEST  /* max for normal walking */
#define DIR_PORTAL      DIR_SOMEWHERE  /* portal direction    */


/*
 * Exit flags.
 * Used in #ROOMS.
 */
#define EX_ISDOOR      BV00
#define EX_CLOSED      BV01
#define EX_LOCKED      BV02
#define EX_SECRET      BV03
#define EX_SWIM           BV04
#define EX_PICKPROOF      BV05
#define EX_FLY         BV06
#define EX_CLIMB       BV07
#define EX_DIG         BV08
#define EX_RES1                   BV09 /* are these res[1-4] important? */
#define EX_NOPASSDOOR        BV10
#define EX_HIDDEN      BV11
#define EX_PASSAGE        BV12
#define EX_PORTAL         BV13
#define EX_RES2           BV14
#define EX_RES3           BV15
#define EX_xCLIMB      BV16
#define EX_xENTER      BV17
#define EX_xLEAVE      BV18
#define EX_xAUTO       BV19
#define EX_RES4           BV20
#define EX_xSEARCHABLE       BV21
#define EX_BASHED                 BV22
#define EX_BASHPROOF              BV23
#define EX_NOMOB       BV24
#define EX_WINDOW      BV25
#define EX_xLOOK       BV26
#define MAX_EXFLAG        26

/*
 * Sector types.
 * Used in #ROOMS.
 */
typedef enum
{
  SECT_INSIDE, SECT_CITY, SECT_FIELD, SECT_FOREST, SECT_HILLS, SECT_MOUNTAIN,
  SECT_WATER_SWIM, SECT_WATER_NOSWIM, SECT_UNDERWATER, SECT_AIR, SECT_DESERT,
  SECT_DUNNO, SECT_OCEANFLOOR, SECT_UNDERGROUND, SECT_FIRE, SECT_ICE, SECT_ACID,
  SECT_PRESSURE, 
  SECT_MAX
} sector_types;

/*
 * Equpiment wear locations.
 * Used in #RESETS.
 */
typedef enum
{
  WEAR_NONE = -1, WEAR_LIGHT = 0, WEAR_FINGER_L, WEAR_FINGER_R, WEAR_NECK_1,
  WEAR_NECK_2, WEAR_BODY, WEAR_HEAD, WEAR_LEGS, WEAR_FEET, WEAR_HANDS,
  WEAR_ARMS, WEAR_SHIELD, WEAR_ABOUT, WEAR_WAIST, WEAR_WRIST_L, WEAR_WRIST_R,
  WEAR_WIELD, WEAR_HOLD, WEAR_DUAL_WIELD, WEAR_EARS, WEAR_EYES,
  WEAR_MISSILE_WIELD, WEAR_TRINKET, WEAR_DATAJACK, MAX_WEAR
	} wear_locations;

	/* Board Types */
	typedef enum { BOARD_NOTE, BOARD_MAIL } board_types;

	/* Auth Flags */
#define FLAG_WRAUTH           1
#define FLAG_AUTH          2

	/***************************************************************************
	 *                                                                         *
	 *                   VALUES OF INTEREST TO AREA BUILDERS                   *
	 *                   (End of this section ... stop here)                   *
	 *                                                                         *
	 ***************************************************************************/

	/*
	 * Conditions.
	 */
	typedef enum
	{
	  COND_DRUNK, COND_FULL, COND_THIRST, COND_BLOODTHIRST, MAX_CONDS
	} conditions;

	/*
	 * Positions.
	 */
	typedef enum
	{
	  POS_DEAD, POS_MORTAL, POS_INCAP, POS_STUNNED, POS_SLEEPING, POS_RESTING,
	  POS_SITTING, POS_FIGHTING, POS_STANDING, POS_MOUNTED, POS_SHOVE, POS_DRAG
	} positions;

	/*
	 * ACT bits for players.
	 */
#define PLR_IS_NPC            BV00  /* Don't EVER set.   */
#define PLR_SHOWLANG          BV01
#define PLR_SHOVEDRAG         BV02
#define PLR_AUTOEXIT          BV03
#define PLR_AUTOLOOT          BV04
#define PLR_AUTOSAC           BV05
#define PLR_BLANK             BV06
#define PLR_OUTCAST           BV07 /* ? Appears unused */
#define PLR_BRIEF             BV08
#define PLR_COMBINE           BV09
#define PLR_PROMPT            BV10
#define PLR_TELNET_GA         BV11

#define PLR_HOLYLIGHT         BV12
#define PLR_WIZINVIS          BV13
#define PLR_ROOMVNUM          BV14

#define PLR_SILENCE           BV15
#define PLR_NO_EMOTE          BV16
#define PLR_ATTACKER          BV17 /* Appears unused */
#define PLR_NO_TELL           BV18
#define PLR_LOG               BV19
#define PLR_DENY              BV20
#define PLR_FREEZE            BV21
#define PLR_KILLER            BV22
#define PLR_NOOC              BV23
#define PLR_LITTERBUG         BV24
#define PLR_ANSI              BV25
#define PLR_SOUND             BV26
#define PLR_AGGRESSIVE        BV27
#define PLR_FLEE              BV28
#define PLR_AUTOGOLD          BV29
#define PLR_AUTOMAP           BV30
#define PLR_AFK               BV31

	/* Bits for pc_data->flags. */
#define PCFLAG_R1                  BV00
#define PCFLAG_DEADLY              BV01     
#define PCFLAG_UNAUTHED            BV02
#define PCFLAG_NORECALL            BV03
#define PCFLAG_NOINTRO             BV04
#define PCFLAG_GAG                 BV05
#define PCFLAG_RETIRED             BV06
#define PCFLAG_GUEST               BV07
#define PCFLAG_NOSUMMON            BV08
#define PCFLAG_PAGERON             BV09
#define PCFLAG_NOTITLE             BV10
#define PCFLAG_ROOM                BV11
#define PCFLAG_BOUND               BV12
#define PCFLAG_DISGUISED           BV13 /* As Defined by Arcturus */
#define PCFLAG_FORCEROLL           BV14
#define PCFLAG_PCOUNCIL            BV15
#define PCFLAG_SPARRING            BV16
#define PCFLAG_STUPID              BV17
#define PCFLAG_FORSAKEN            BV18
#define PCFLAG_ULTALK              BV19
#define PCFLAG_IMMORTAL_ALT        BV20
#define PCFLAG_BOUNTY_SPEC         BV21 /* Bounty level reward requested by Soul */
#define PCFLAG_DATAJACK            BV22 /* Unlocks the datajack wearloc */
#define PCFLAG_HIDE_SKILLS         BV23 /* Hide force skills on the prac list */

/* by Arcturus */
#define NAME(ch)        IS_NPC(ch) ? ch->short_descr : \
                        IS_SET(ch->pcdata->flags, PCFLAG_DISGUISED) ? \
                         ch->pcdata->disguisename : ch->name

#define IS_AMMO( obj )    ( obj->item_type == ITEM_AMMO     || obj->item_type == ITEM_BATTERY || obj->item_type == ITEM_SLUGAMMO \
                         || obj->item_type == ITEM_FUELCELL || obj->item_type == ITEM_BOLT    || obj->item_type == ITEM_FLECHETTE \
                         || obj->item_type == ITEM_GRENADE ) 

/* As Defined by Arcturus, Cloaking under construction */
#define SHIPFLAG_CLOAKED             BV00
#define SHIPFLAG_OVERDRIVENODE       BV01 
#define SHIPFLAG_AFTERBURNER         BV02
/* Sabotage skill requirement - Arcturus */
#define SHIPFLAG_SABOTAGEDLASERS     BV03
#define SHIPFLAG_SABOTAGEDIONS       BV04
#define SHIPFLAG_SABOTAGEDENGINE     BV05
#define SHIPFLAG_SABOTAGEDTURRET1    BV06
#define SHIPFLAG_SABOTAGEDTURRET2    BV07
#define SHIPFLAG_SABOTAGEDLAUNCHERS  BV08
/* Code for Redirection -Arcuturs */
#define SHIPFLAG_SHIELDRLASER        BV09
#define SHIPFLAG_SHIELDRENGINE       BV10
#define SHIPFLAG_ENGINERLASER        BV11
#define SHIPFLAG_ENGINERSHIELD       BV12
#define SHIPFLAG_LASERRENGINE        BV13
#define SHIPFLAG_LASERRSHIELD        BV14
/* Laser Linking -Arcturus */
#define SHIPFLAG_DUALLASER           BV15
#define SHIPFLAG_TRILASER            BV16
#define SHIPFLAG_QUADLASER           BV17
#define SHIPFLAG_DUALION             BV18
#define SHIPFLAG_TRIION              BV19
#define SHIPFLAG_QUADION             BV20
/* Ship Simulator, Installed by Arcturus, written by Ackbar */
#define SHIPFLAG_SIMULATOR           BV21
/* Dual Launchers -Arcturus */
#define SHIPFLAG_DUALMISSILE         BV22
#define SHIPFLAG_DUALTORPEDO         BV23
#define SHIPFLAG_DUALROCKET          BV24
#define SHIPFLAG_SABOTAGEDRLAUNCHERS BV25
#define SHIPFLAG_SABOTAGEDTLAUNCHERS BV26
/* Extra Shipflags */
#define SHIPFLAG_R27                 BV27
#define SHIPFLAG_R28                 BV28
#define SHIPFLAG_R29                 BV29
#define SHIPFLAG_R30                 BV30
#define SHIPFLAG_R31                 BV31

	typedef enum
	{
	  TIMER_NONE, TIMER_RECENTFIGHT, TIMER_SHOVEDRAG, TIMER_DO_FUN, 
	TIMER_APPLIED, TIMER_PKILLED } timer_types;

	struct timer_data
	{
	    TIMER  *   prev;
	    TIMER  *   next;
	    DO_FUN *   do_fun;
	    int     value;
	    sh_int  type;
	    sh_int  count;
	};


	/*
	 * Channel bits.
	 */
#define  CHANNEL_AUCTION      BV00
#define  CHANNEL_CHAT         BV01
#define  CHANNEL_QUEST        BV02
#define  CHANNEL_IMMTALK      BV03
#define  CHANNEL_MUSIC        BV04
#define  CHANNEL_ASK          BV05
#define  CHANNEL_SHOUT        BV06
#define  CHANNEL_YELL         BV07
#define  CHANNEL_MONITOR       BV08
#define  CHANNEL_LOG           BV09
#define  CHANNEL_PLAYERCOUNCIL BV10
#define  CHANNEL_CLAN          BV11
#define  CHANNEL_BUILD         BV12
#define  CHANNEL_107           BV13
#define  CHANNEL_AVTALK        BV14  /* No longer used */
#define  CHANNEL_COMM          BV15
#define  CHANNEL_TELLS         BV16
#define  CHANNEL_NEWBIE        BV17
#define  CHANNEL_TRANSMIT      BV18
#define  CHANNEL_OOC           BV19
#define  CHANNEL_SHIP          BV20
#define  CHANNEL_SYSTEM        BV21
#define  CHANNEL_SPACE         BV22
#define  CHANNEL_ULTALK        BV23

#define CHANNEL_CLANTALK      CHANNEL_CLAN

/* Couple of macros to help make the talk_channel cleaner.
 * -Arcturus
 */
#define REQUIRES_COMLINK(channel)  channel == CHANNEL_CHAT     ? TRUE \
                                 : channel == CHANNEL_CLAN     ? TRUE \
                                 : channel == CHANNEL_TRANSMIT ? TRUE \
                                 : FALSE

#define IS_IC_CHANNEL(channel)     channel == CHANNEL_CHAT     ? TRUE \
                                 : channel == CHANNEL_CLAN     ? TRUE \
                                 : channel == CHANNEL_TRANSMIT ? TRUE \
                                 : channel == CHANNEL_SHIP     ? TRUE \
                                 : channel == CHANNEL_SHOUT    ? TRUE \
                                 : channel == CHANNEL_YELL     ? TRUE \
                                 : channel == CHANNEL_SYSTEM   ? TRUE \
                                 : channel == CHANNEL_SPACE    ? TRUE \
                                 : FALSE

	/* Area defines - Scryn 8/11
	 *
	 */
#define AREA_DELETED       BV00
#define AREA_LOADED                BV01

	/* Area flags - Narn Mar/96 */
#define AFLAG_NOPKILL               BV00

	/*
	 * Prototype for a mob.
	 * This is the in-memory version of #MOBILES.
	 */
	struct   mob_index_data
	{
	    MOB_INDEX_DATA * next;
	    MOB_INDEX_DATA * next_sort;
	    SPEC_FUN *    spec_fun;
	    SPEC_FUN *          spec_2;
	    SHOP_DATA *      pShop;
	    REPAIR_DATA * rShop;
	    MPROG_DATA *  mudprogs;
	    int        progtypes;
	    char *     player_name;
	    char *     short_descr;
	    char *     long_descr;
	    char *     description;
	    int     vnum;
	    sh_int     count;
	    sh_int     killed;
	    sh_int     sex;
	    sh_int     level;
	    int        act;
	    int        affected_by;
	    sh_int     alignment;
	    sh_int     mobthac0;      /* Unused */
	    sh_int     ac;
	    sh_int     hitnodice;
	    sh_int     hitsizedice;
	    sh_int     hitplus;
	    sh_int     damnodice;
	    sh_int     damsizedice;
	    sh_int     damplus;
	    sh_int     numattacks;
	    int        gold;
	    int        exp;
	    int        xflags;
	    int        resistant;
	    int        immune;
	    int        susceptible;
	    int        attacks;
	    int        defenses;
	    int        speaks;
	    int     speaking;
	    sh_int     position;
	    sh_int     defposition;
	    sh_int     height;
            sh_int     mod_height;
	    sh_int     weight;
	    sh_int     race;
	    sh_int     hitroll;
	    sh_int     damroll;
	    sh_int     perm_str;
	    sh_int     perm_int;
	    sh_int     perm_wis;
	    sh_int     perm_dex;
	    sh_int     perm_con;
	    sh_int     perm_cha;
	    sh_int     perm_lck;
	    sh_int     perm_frc;
	    sh_int     saving_poison_death;
	    sh_int     saving_wand;
	    sh_int     saving_para_petri;
	    sh_int     saving_breath;
	    sh_int     saving_spell_staff;
	    int                 vip_flags;
	};


	struct hunt_hate_fear
	{
	    char *     name;
	    CHAR_DATA *      who;
	};

	struct fighting_data
	{
	    CHAR_DATA *      who;
	    int        xp;
	    sh_int     align;
	    sh_int     duration;
	    sh_int     timeskilled;
	};

	struct   editor_data
	{
	    sh_int     numlines;
	    sh_int     on_line;
	    sh_int     size;
	    char    line[49][81];
	};

	struct   extracted_char_data
	{
	    EXTRACT_CHAR_DATA * next;
	    CHAR_DATA *      ch;
	    ROOM_INDEX_DATA *   room;
	    ch_ret     retcode;
	    bool    extract;
	};

	/*
	 * One character (PC or NPC).
	 * (Shouldn't most of that build interface stuff use substate, dest_buf,
	 * spare_ptr and tempnum?  Seems a little redundant)
	 */
	struct   char_data
	{
	    CHAR_DATA *      next;
	    CHAR_DATA *      prev;
	    CHAR_DATA *      next_in_room;
	    CHAR_DATA *      prev_in_room;
            CHAR_DATA *      next_watcher;
            CHAR_DATA *      prev_watcher;
	    CHAR_DATA *      master;
	    CHAR_DATA *      leader;
	    FIGHT_DATA *  fighting;
	    CHAR_DATA *      reply;
	    CHAR_DATA *	     rebeep;
	    CHAR_DATA *      switched;
	    CHAR_DATA *      mount;
	    HHF_DATA *    hunting;
	    HHF_DATA *    fearing;
	    HHF_DATA *    hating;
	    SPEC_FUN *    spec_fun;
	    SPEC_FUN *    spec_2;
	    MPROG_ACT_LIST * mpact;
	    int        mpactnum;
	    sh_int     mpscriptpos;
	    MOB_INDEX_DATA * pIndexData;
	    DESCRIPTOR_DATA *   desc;
	    AFFECT_DATA * first_affect;
	    AFFECT_DATA * last_affect;
	    NOTE_DATA *      pnote;
	    NOTE_DATA *      comments;
	    OBJ_DATA *    first_carrying;
	    OBJ_DATA *    last_carrying;
            OBJ_DATA *		on;
	    ROOM_INDEX_DATA *   in_room;
	    ROOM_INDEX_DATA *   was_in_room;
	    ROOM_INDEX_DATA *   was_sentinel;
            HOME_DATA       *   plr_home;
            ROOM_INDEX_DATA *   watching;
	    PC_DATA *     pcdata;
	    DO_FUN *      last_cmd;
	    DO_FUN *      prev_cmd;   /* mapping */
	    void *     dest_buf;
	    void *     dest_buf_2;
	    void *     spare_ptr;
	    int        tempnum;
	    EDITOR_DATA * editor;
	    TIMER   *  first_timer;
	    TIMER   *  last_timer;
	    char *     name;
	    char *     short_descr;
	    char *     long_descr;
	    char *     description;
	    sh_int     magic_resistance;
	    sh_int     damage_resistance;
	    sh_int     fstyle;
	    sh_int     evasive_skill;
	    sh_int     agressive_skill;
	    sh_int     offensive_skill;
	    sh_int     defensive_skill;
            sh_int     force_roll;
	    char *     lastmset;
	    char *     lastadvance;
	    sh_int     bonus_attacks;
	    sh_int     num_fighting;
	    sh_int     substate;
	    sh_int     sex;
	    sh_int     race;
	    sh_int              top_level;
	    sh_int              skill_level[MAX_ABILITY];
	    sh_int     trust;
	    int        played;
	    int        lastpaid;
	    time_t     logon;
	    time_t     save_time;
	    sh_int     timer;
	    sh_int     wait;
	    sh_int     blood;
	    sh_int     hit;
	    sh_int     max_hit;
	    sh_int     mana;
	    sh_int     max_mana;
	    sh_int     move;
	    sh_int     max_move;
	    sh_int     numattacks;
	    int        gold;
	    long    experience[MAX_ABILITY];
	    int     act;
	    int        affected_by;
	    int        carry_weight;
	    int        carry_number;
	    int        xflags;
	    int	       extra;
	    int        resistant;
	    int        immune;
	    int        susceptible;
	    int        attacks;
	    int        defenses;
	    int        speaks;
	    int        speaking;
	    sh_int     saving_poison_death;
	    sh_int     saving_wand;
	    sh_int     saving_para_petri;
	    sh_int     saving_breath;
	    sh_int     saving_spell_staff;
	    sh_int     alignment;
	    sh_int     barenumdie;
	    sh_int     baresizedie;
	    sh_int     mobthac0;
	    sh_int     hitroll;
	    sh_int     damroll;
	    sh_int     hitplus;
	    sh_int     damplus;
	    sh_int     position;
	    sh_int     defposition;
	    sh_int     height;
            sh_int     mod_height;
	    sh_int     weight;
	    sh_int     armor;
	    sh_int     wimpy;
	    int        deaf;
	    sh_int     perm_str;
	    sh_int     perm_int;
	    sh_int     perm_wis;
	    sh_int     perm_dex;
	    sh_int     perm_con;
	    sh_int     perm_cha;
	    sh_int     perm_lck;
	    sh_int     perm_frc;
	    sh_int     mod_str;
	    sh_int     mod_int;
	    sh_int     mod_wis;
	    sh_int     mod_dex;
	    sh_int     mod_con;
	    sh_int     mod_cha;
	    sh_int     mod_lck;
	    sh_int     mod_frc;
	    sh_int     mental_state;     /* simplified */
	    sh_int     emotional_state;  /* simplified */
	    int        pagelen;                        /* BUILD INTERFACE */
	    sh_int     inter_page;                     /* BUILD INTERFACE */
	    sh_int     inter_type;                     /* BUILD INTERFACE */
	    char       *inter_editing;                 /* BUILD INTERFACE */
	    int        inter_editing_vnum;             /* BUILD INTERFACE */
	    sh_int     inter_substate;                 /* BUILD INTERFACE */
	    int        retran;
	    int        regoto;
	    sh_int     mobinvis;   /* Mobinvis level SB */
	    int                 vip_flags;
	    sh_int              backup_wait;   /* reinforcements */
	    int                 backup_mob;     /* reinforcements */
	    sh_int              was_stunned;
	    char            *   mob_clan;    /* for spec_clan_guard.. set by postguard */
	    GUARD_DATA      *   guard_data;
	    sh_int              main_ability;
	    sh_int              subclass;
	    sh_int              sniperweapon;
	    sh_int              cmd_recurse;
            sh_int              smoke_timer;
            OBJ_DATA        *   supermob;
            sh_int              priority; /* Weapons handling */
            sh_int              balance;  /* Weapons handling */
            /* This is racial selection data */
            sh_int   skin_type;
            sh_int   mod_skin_type;
            sh_int   skin_tone;
            sh_int   mod_skin_tone;
            sh_int   eye_color;
            sh_int   mod_eye_color;
            sh_int   hair_color;
            sh_int   mod_hair_color;
            sh_int   nose;
            sh_int   mod_nose;
            sh_int   ears;
            sh_int   mod_ears;
            sh_int   lips;
            sh_int   mod_lips;
            sh_int   mutations;
            sh_int   mob_followers;       /* Charmies */
	};


	struct killed_data
	{
	    int     vnum;
	    char    count;
	};

	/*
	 * Data which only PC's have.
	 */
	struct   pc_data
	{
	    CLAN_DATA *      clan;
	    AREA_DATA *      area;
	    char *     homepage;
	    char *     clan_name;
            ACCOUNT_DATA *   account;
            char *     account_name;
	    char *     pwd;
	    char *     email;
	    char *     bamfin;
	    char *     bamfout;
	    char *              rank;
	    char *     title;
	    char *     bestowments;   /* Special bestowed commands     */
            char *     disguisename;  /* as defined by Arcturus */
	    int	       clanlevel;
            sh_int     rank_sn;
	    int         status;
	    int                 flags;      /* Whether the player is deadly and whatever else we add.      */
	    int        pkills;     /* Number of pkills on behalf of clan */
	    int        pdeaths; /* Number of times pkilled (legally)  */
	    int        mkills;     /* Number of mobs killed         */
	    int        mdeaths; /* Number of deaths due to mobs       */
	    int        illegal_pk; /* Number of illegal pk's committed   */
	    long int          outcast_time;  /* The time at which the char was outcast */
	    long int            restore_time;  /* The last time the char did a restore all */
	    int     r_range_lo; /* room range */
	    int     r_range_hi;
	    int     m_range_lo; /* mob range  */
	    int     m_range_hi;
	    int     o_range_lo; /* obj range  */
	    int     o_range_hi;    
	    sh_int     wizinvis;   /* wizinvis level */
	    sh_int     min_snoop;  /* minimum snoop level */
	    sh_int     condition   [MAX_CONDS];
            sh_int     min_condition[MAX_CONDS];
	    sh_int     learned     [MAX_SKILL]; /* Naturally learned skills */
            sh_int     item_skill  [MAX_SKILL]; /* Skills from items */
            sh_int     item_bonus  [MAX_SKILL];
	    KILLED_DATA      killed      [MAX_KILLTRACK];
	    sh_int     quest_number;  /* current *QUEST BEING DONE* DON'T REMOVE! */
	    int     quest_curr; /* current number of quest points */
	    int        quest_accum;   /* quest points accumulated in players life */
	    int        auth_state;
	    time_t     release_date;  /* Auto-helling.. Altrag */
	    char *     helled_by;
	    char *     bio;     /* Personal Bio */
	    char *     authed_by;  /* what crazy imm authed this name ;) */
	    SKILLTYPE *      special_skills[5]; /* personalized skills/spells */
	    char *     prompt;     /* User config prompts */
	    char *     subprompt;  /* Substate prompt */
	    sh_int     pagerlen;   /* For pager (NOT menus) */
	    bool    openedtourney;
	    sh_int              addiction[10];
	    sh_int              drug_level[10];
	    int                 wanted_flags;
	    long    bank;
	    ALIAS_DATA *	first_alias;
	    ALIAS_DATA *	last_alias;
            TIME_INFO_DATA      birthday;
            sh_int              age;
            sh_int              age_mod;
	};



	/*
	 * Liquids.
	 */
#define LIQ_WATER        0
#define LIQ_MAX      19

	struct   liq_type
	{
	    char *  liq_name;
	    char *  liq_color;
	    sh_int  liq_affect[3];
	};



	/*
	 * Extra description data for a room or object.
	 */
	struct   extra_descr_data
	{
	    EXTRA_DESCR_DATA *next;   /* Next in list                     */
	    EXTRA_DESCR_DATA *prev;   /* Previous in list                 */
	    char *keyword;              /* Keyword in look/examine          */
	    char *description;          /* What to see                      */
	};



	/*
	 * Prototype for an object.
	 */
	struct   obj_index_data
	{
	    OBJ_INDEX_DATA * next;
	    OBJ_INDEX_DATA * next_sort;
	    EXTRA_DESCR_DATA *  first_extradesc;
	    EXTRA_DESCR_DATA *  last_extradesc;
	    AFFECT_DATA * first_affect;
	    AFFECT_DATA * last_affect;
	    MPROG_DATA *  mudprogs;               /* objprogs */
	    int        progtypes;              /* objprogs */
	    char *     name;
	    char *     short_descr;
	    char *     description;
	    char *     action_desc;
	    int        vnum;
	    sh_int              level;
	    sh_int     item_type;
	    int        extra_flags;
	    int        magic_flags; /*Need more bitvectors for spells - Scryn*/
	    int        wear_flags;
	    sh_int     count;
	    sh_int     weight;
	    long        cost;
	    int        value [6];
	    int        serial;
	    sh_int     layers;
	    int        rent;       /* Unused */
	};


	/*
	 * One object.
	 */
	struct   obj_data
	{
	    OBJ_DATA *    next;
	    OBJ_DATA *    prev;
	    OBJ_DATA *    next_content;
	    OBJ_DATA *    prev_content;
	    OBJ_DATA *    first_content;
	    OBJ_DATA *    last_content;
	    OBJ_DATA *    in_obj;
/*          Code used for using remote detonations */
            OBJ_DATA *    detonator; 
            OBJ_DATA *    first_triggered;
            OBJ_DATA *    last_triggered;
            OBJ_DATA *    next_triggered;
            OBJ_DATA *    prev_triggered;
	    CHAR_DATA *   carried_by;
            CHAR_DATA *   stolen_from;

	    EXTRA_DESCR_DATA *  first_extradesc;
	    EXTRA_DESCR_DATA *  last_extradesc;
	    AFFECT_DATA * first_affect;
	    AFFECT_DATA * last_affect;
	    OBJ_INDEX_DATA * pIndexData;
	    ROOM_INDEX_DATA *   in_room;
	    char *     armed_by;
	    char *     name;
	    char *     short_descr;
	    char *     description;
	    char *     action_desc;
	    sh_int     item_type;
	    sh_int     mpscriptpos;
	    int        extra_flags;
	    int        magic_flags; /*Need more bitvectors for spells - Scryn*/
	    int        wear_flags; 
	    int        blaster_setting;
	    MPROG_ACT_LIST * mpact;      /* mudprogs */
	    int        mpactnum;   /* mudprogs */
	    sh_int     wear_loc;
            sh_int     weight;
            int        cost;
            sh_int     level;
            sh_int     timer;
            int        value [6];
            sh_int     count;      /* support for object grouping */
            int        serial;     /* serial number         */
            int        layers;
};


#define KEY_DIGITAL        0
#define KEY_ANALOG         1
#define KEY_CUSTOM_ANALOG  2
#define KEY_CUSTOM_DIGITAL 3
#define LOCK_MAX           4

/*
 * Exit data.
 */
struct   exit_data
{
    EXIT_DATA *      prev;    /* previous exit in linked list  */
    EXIT_DATA *      next;    /* next exit in linked list   */
    EXIT_DATA *      rexit;      /* Reverse exit pointer    */
    ROOM_INDEX_DATA *   to_room; /* Pointer to destination room   */
    char *     keyword; /* Keywords for exit or door  */
    char *     description;   /* Description of exit     */
    int        vnum;    /* Vnum of room exit leads to */
    int        rvnum;      /* Vnum of room in opposite dir  */
    int        exit_info;  /* door states & other flags  */
    int        key;     /* Key vnum       */
    sh_int     locktype;   /* Lock Type */
    sh_int     vdir;    /* Physical "direction"    */
    sh_int     distance;   /* how far to the next room   */
};



/*
 * Reset commands:
 *   '*': comment
 *   'M': read a mobile
 *   'O': read an object
 *   'P': put object in object
 *   'G': give object to mobile
 *   'E': equip object to mobile
 *   'H': hide an object
 *   'B': set a bitvector
 *   'T': trap an object
 *   'D': set state of door
 *   'R': randomize room exits
 *   'S': stop (end of list)
 */

/*
 * Area-reset definition.
 */
struct   reset_data
{
    RESET_DATA *  next;
    RESET_DATA *  prev;
    char    command;
    int        extra;
    int        arg1;
    int        arg2;
    int        arg3;
};

/* Constants for arg2 of 'B' resets. */
#define  BIT_RESET_DOOR       0
#define BIT_RESET_OBJECT      1
#define BIT_RESET_MOBILE      2
#define BIT_RESET_ROOM        3
#define BIT_RESET_TYPE_MASK      0xFF  /* 256 should be enough */
#define BIT_RESET_DOOR_THRESHOLD 8
#define BIT_RESET_DOOR_MASK      0xFF00   /* 256 should be enough */
#define BIT_RESET_SET         BV30
#define BIT_RESET_TOGGLE      BV31
#define BIT_RESET_FREEBITS   0x3FFF0000   /* For reference */



/*
 * Area definition.
 */
struct   area_data
{
    AREA_DATA *      next;
    AREA_DATA *      prev;
    AREA_DATA *      next_sort;
    AREA_DATA *      prev_sort;
    RESET_DATA *  first_reset;
    RESET_DATA *  last_reset;
    PLANET_DATA *       planet;
    AREA_DATA *      next_on_planet;
    AREA_DATA *      prev_on_planet;
    char *     name;
    char *     filename;
    int                 flags;
    sh_int              status;  /* h, 8/11 */
    sh_int     age;
    sh_int     nplayer;
    sh_int     reset_frequency;
    int        low_r_vnum;
    int        hi_r_vnum;
    int        low_o_vnum;
    int        hi_o_vnum;
    int        low_m_vnum;
    int        hi_m_vnum;
    int        low_soft_range;
    int        hi_soft_range;
    int        low_hard_range;
    int        hi_hard_range;
    char *     author; /* Scryn */
    char *              resetmsg; /* Rennard */
    RESET_DATA *  last_mob_reset;
    RESET_DATA *  last_obj_reset;
    sh_int     max_players;
    int        mkills;
    int        mdeaths;
    int        pkills;
    int        pdeaths;
    int        gold_looted;
    int        illegal_pk;
    int        high_economy;
    int        low_economy;
    WEATHER_DATA *	weather; /* FB */
};



/*
 * Load in the gods building data. -- Altrag
 */
struct   godlist_data
{
    GOD_DATA *    next;
    GOD_DATA *    prev;
    int        level;
    int        low_r_vnum;
    int        hi_r_vnum;
    int        low_o_vnum;
    int        hi_o_vnum;
    sh_int     low_m_vnum;
    sh_int     hi_m_vnum;
};


/*
 * Used to keep track of system settings and statistics     -Thoric
 */
struct   system_data
{
    int     maxplayers;    /* Maximum players this boot   */
    int     alltimemax;    /* Maximum players ever   */
    char *  time_of_max;      /* Time of max ever */
    bool NO_NAME_RESOLVING;   /* Hostnames are not resolved  */
    bool       DENY_NEW_PLAYERS; /* New players cannot connect  */
    bool WAIT_FOR_AUTH;    /* New players must be auth'ed */
    sh_int  read_all_mail;    /* Read all player mail(was 54)*/
    sh_int  read_mail_free;      /* Read mail for free (was 51) */
    sh_int  write_mail_free;  /* Write mail for free(was 51) */
    sh_int  take_others_mail; /* Take others mail (was 54)   */
    sh_int  muse_level;    /* Level of muse channel */
    sh_int  think_level;      /* Level of think channel LEVEL_HIGOD*/
    sh_int  build_level;      /* Level of build channel LEVEL_BUILD*/
    sh_int  log_level;     /* Level of log channel LEVEL LOG*/
    sh_int  level_modify_proto;  /* Level to modify prototype stuff LEVEL_LESSER */
    sh_int  level_override_private; /* override private flag */
    sh_int  level_mset_player;   /* Level to mset a player */
    sh_int  stun_plr_vs_plr;  /* Stun mod player vs. player */
    sh_int  stun_regular;     /* Stun difficult */
    sh_int  dam_plr_vs_plr;      /* Damage mod player vs. player */
    sh_int  dam_plr_vs_mob;      /* Damage mod player vs. mobile */
    sh_int  dam_mob_vs_plr;      /* Damage mod mobile vs. player */
    sh_int  dam_mob_vs_mob;      /* Damage mod mobile vs. mobile */
    sh_int  level_getobjnotake;     /* Get objects without take flag */
    sh_int      level_forcepc;          /* The level at which you can use force on players. */
    sh_int  max_sn;        /* Max skills */
    char       *guild_overseer;         /* Pointer to char containing the name of the */
    char       *guild_advisor;      /* guild overseer and advisor. */ 
    int     save_flags;    /* Toggles for saving conditions */
    sh_int  save_frequency;      /* How old to autosave someone */
};


/*
 * Room type.
 */
struct   room_index_data
{
    ROOM_INDEX_DATA *   next;
    ROOM_INDEX_DATA *   next_sort;
    CHAR_DATA *      first_person;
    CHAR_DATA *      last_person;
    CHAR_DATA *      first_watcher;
    CHAR_DATA *      last_watcher;
    OBJ_DATA *    first_content;
    OBJ_DATA *    last_content;
    EXTRA_DESCR_DATA *  first_extradesc;
    EXTRA_DESCR_DATA *  last_extradesc;
    AREA_DATA *      area;
    EXIT_DATA *      first_exit;
    EXIT_DATA *      last_exit;
    SHIP_DATA *   first_ship;
    SHIP_DATA *   last_ship;  
    char *     name;
    char *     description;
    int        vnum;
    int        room_flags;
    MPROG_ACT_LIST * mpact;               /* mudprogs */
    int        mpactnum;            /* mudprogs */
    MPROG_DATA *  mudprogs;            /* mudprogs */
    sh_int     mpscriptpos;
    int        progtypes;           /* mudprogs */
    sh_int     light;
    sh_int     sector_type;
    int        tele_vnum;
    sh_int     tele_delay;
    sh_int     tunnel;          /* max people that will fit */
};

/*
 * Delayed teleport type.
 */
struct   teleport_data
{
    TELEPORT_DATA *  next;
    TELEPORT_DATA *  prev;
    ROOM_INDEX_DATA *   room;
    sh_int     timer;
};


/*
 * Types of skill numbers.  Used to keep separate lists of sn's
 * Must be non-overlapping with spell/skill types,
 * but may be arbitrary beyond that.
 */
#define TYPE_UNDEFINED               -1
#define TYPE_HIT                     1000  /* allows for 1000 skills/spells */
#define TYPE_HERB                    2000  /* allows for 1000 attack types  */
#define TYPE_EXPLOSIVE               3000
#define TYPE_MEDICINE                4000  
#define TYPE_PERSONAL                5000  /* allows for 1000 herb types    */

/*
 *  Target types.
 */
typedef enum
{
  TAR_IGNORE, TAR_CHAR_OFFENSIVE, TAR_CHAR_DEFENSIVE, TAR_CHAR_SELF,
  TAR_OBJ_INV
} target_types;

typedef enum
{
  SKILL_UNKNOWN, SKILL_SPELL, SKILL_SKILL, SKILL_DESIGN, SKILL_WEAPON, SKILL_TONGUE,
  SKILL_HERB, SKILL_EXPLOSIVE, SKILL_MEDICINE 	
} skill_types;


struct timerset
{
  int num_uses;
  struct timeval total_time;
  struct timeval min_time;
  struct timeval max_time;
};



/*
 * Skills include spells as a particular case.
 */
struct   skill_type
{
    char *  name;       /* Name of skill     */
    SPELL_FUN *   spell_fun;     /* Spell pointer (for spells) */
    DO_FUN *   skill_fun;     /* Skill pointer (for skills) */
    sh_int  target;        /* Legal targets     */
    sh_int  minimum_position; /* Position for caster / user */
    sh_int  slot;       /* Slot for #OBJECT loading   */
    sh_int  min_mana;      /* Minimum mana used    */
    sh_int  beats;         /* Rounds required to use skill  */
    char *  noun_damage;      /* Damage message    */
    char *  msg_off;    /* Wear off message     */
    sh_int  guild;         /* Which guild the skill belongs to */
    sh_int  min_level;     /* Minimum level to be able to cast */
    sh_int  type;       /* Spell/Skill/Weapon/Tongue  */
    int     flags;         /* extra stuff       */
    char *  hit_char;      /* Success message to caster  */
    char *  hit_vict;      /* Success message to victim  */
    char *  hit_room;      /* Success message to room */
    char *  miss_char;     /* Failure message to caster  */
    char *  miss_vict;     /* Failure message to victim  */
    char *  miss_room;     /* Failure message to room */
    char *  die_char;      /* Victim death msg to caster */
    char *  die_vict;      /* Victim death msg to victim */
    char *  die_room;      /* Victim death msg to room   */
    char *  imm_char;      /* Victim immune msg to caster   */
    char *  imm_vict;      /* Victim immune msg to victim   */
    char *  imm_room;      /* Victim immune msg to room  */
    char *  dice;       /* Dice roll         */
    int     value;         /* Misc value        */
    char saves;         /* What saving spell applies  */
    char difficulty;    /* Difficulty of casting/learning */
    SMAUG_AFF *   affects;    /* Spell affects, if any   */
    char *  components;    /* Spell components, if any   */
    char *  teachers;      /* Skill requires a special teacher */
    char participants;     /* # of required participants */
    struct  timerset userec;  /* Usage record         */
    int         alignment;              /* for jedi powers */
};


struct  auction_data
{
    OBJ_DATA  * item;   /* a pointer to the item */
    CHAR_DATA * seller; /* a pointer to the seller - which may NOT quit */
    CHAR_DATA * buyer;  /* a pointer to the buyer - which may NOT quit */
    int         bet;    /* last bet - or 0 if noone has bet anything */
    int         deposit; /* Requirement to place an auction */
    sh_int      going;  /* 1,2, sold */
    sh_int      pulse;  /* how many pulses (.25 sec) until another call-out ? */
    int  starting;
    bool        cur_auction;
};


/*
 * These are skill_lookup return values for common skills and spells.
 */
extern sh_int   gsn_starfighters;
extern sh_int   gsn_midships;
extern sh_int   gsn_frigates;
extern sh_int   gsn_capitalships;
extern sh_int   gsn_supercapitalships;
extern sh_int   gsn_weaponsystems;
extern sh_int   gsn_navigation;
extern sh_int   gsn_shipsystems;
extern sh_int   gsn_tractorbeams;
extern sh_int   gsn_shipmaintenance; 
extern sh_int   gsn_spacecombat;
extern sh_int   gsn_spacecombat2;
extern sh_int   gsn_spacecombat3;
extern sh_int   gsn_docking;

/* Below piloting by Arcturus */
extern sh_int   gsn_burn;
extern sh_int   gsn_overdrive;
extern sh_int   gsn_evade;
extern sh_int   gsn_cloak;

extern sh_int   gsn_mpdamage;

extern sh_int   gsn_reinforcements;
extern sh_int   gsn_postguard;

extern sh_int   gsn_addpatrol;
extern sh_int   gsn_eliteguard;
extern sh_int   gsn_elitepatrol;
extern sh_int   gsn_specialforces;
extern sh_int   gsn_jail;
extern sh_int   gsn_smalltalk;
extern sh_int   gsn_propeganda;
extern sh_int   gsn_bribe;
extern sh_int   gsn_seduce;
extern sh_int   gsn_masspropeganda;

/* Gather intelligence, and battlecry by Arcturus */
extern sh_int   gsn_gather_intelligence;
extern sh_int   gsn_battlecry;

extern sh_int   gsn_torture;
extern sh_int   gsn_snipe;
extern sh_int   gsn_throw;
extern sh_int   gsn_disguise;
extern sh_int   gsn_mine;
extern sh_int   gsn_grenades;
extern sh_int   gsn_first_aid;
extern sh_int   gsn_sabotage;
extern sh_int   gsn_slice;
extern sh_int   gsn_dclaws;
extern sh_int   gsn_dbreath;

extern sh_int   gsn_deflect; /* Deflect by Arcturus */

/* Arcturus Smuggling Skills */
extern sh_int   gsn_palm;
extern sh_int   gsn_tuck;
extern sh_int   gsn_seal;
extern sh_int   gsn_slide;

/* Combat Skills by Arcturus */
extern sh_int   gsn_spray; 
extern sh_int   gsn_dart_throwing;
extern sh_int   gsn_combat_reflexes;
extern sh_int   gsn_force_reflexes;

extern sh_int   gsn_maskaura;

/* Medical stuff by Arcturus*/
extern sh_int   gsn_makemedpac;
extern sh_int   gsn_makeinoculator;
extern sh_int   gsn_inoculate;
extern sh_int   gsn_makeshot;
extern sh_int   gsn_concentrate;
extern sh_int   gsn_brew;
extern sh_int   gsn_mix;
extern sh_int   gsn_loremedicine;
extern sh_int   gsn_revive;
extern sh_int   gsn_makedart;
extern sh_int   gsn_makemedicine; /* Yep, that's right */
extern sh_int   gsn_salves;       /* Borrowed idea from electronics. Might help medicine get started. */

extern sh_int   gsn_makeblowgun;
extern sh_int   gsn_makeblowdart;
extern sh_int   gsn_blowguns;

/* Espionage skills by Arcturus */
extern sh_int   gsn_detonators;
extern sh_int   gsn_juryrig_explosives;
extern sh_int   gsn_juryrig_trap;
extern sh_int   gsn_traps;
extern sh_int   gsn_electronics;
extern sh_int   gsn_bombard;
extern sh_int   gsn_deadeye;
extern sh_int   gsn_improvised_weapons;
extern sh_int   gsn_improvise_weapon;

/* Pure item skills by Lajos */
#define WEAPON_MASTER_BONUS 50
extern sh_int   gsn_weapons_master;
extern sh_int   gsn_improved_concentration;
extern sh_int   gsn_auto_inject;

/* Expanded throwing skills by Arcturus */
extern sh_int   gsn_saber_throwing;
extern sh_int   gsn_telekinetic_throwing;
extern sh_int   gsn_axe_throwing;
extern sh_int   gsn_dagger_throwing;
extern sh_int   gsn_spear_throwing;
extern sh_int   gsn_entangling_throw; 

/* Elemental affect skills by Lajos */
extern sh_int   gsn_blaze;
extern sh_int   gsn_drown;
extern sh_int   gsn_freeze;
extern sh_int   gsn_melt;
extern sh_int   gsn_crush;

/* Skills moved to espionage, but not espionage originals 
 * think detrap is from smaug, Raijen wrote trace comlink.
 * Pretty sure I rewrote it though.
 * -Lajos
 */
extern sh_int   gsn_detrap;
extern sh_int   gsn_trace_comlink;

extern sh_int   gsn_beg;
extern sh_int   gsn_makeblade;
extern sh_int	gsn_makebludgeon;
extern sh_int   gsn_makejewelry;
extern sh_int   gsn_makeblaster;
extern sh_int   gsn_makelight;
extern sh_int   gsn_makecomlink;
extern sh_int   gsn_makegrenade;
extern sh_int   gsn_makelandmine;
extern sh_int   gsn_makearmor;
extern sh_int   gsn_makeshield;
extern sh_int   gsn_makecontainer;
extern sh_int   gsn_repairitem;
extern sh_int   gsn_gemcutting;
extern sh_int   gsn_lightsaber_crafting;
extern sh_int   gsn_doublelightsaber_crafting;
extern sh_int   gsn_spice_refining;
extern sh_int   gsn_makeforcepike;
extern sh_int   gsn_makedrinkcon;
extern sh_int   gsn_embed_comlink; /* Embedding by Arcturus */
extern sh_int   gsn_makefurniture;
extern sh_int   gsn_makerepairkit;
extern sh_int   gsn_droid_repair;
extern sh_int   gsn_makekeyring;
extern sh_int   gsn_makeflechette;
extern sh_int   gsn_makeammo;
extern sh_int   gsn_makeexplosive;
extern sh_int   gsn_make_electronics;
extern sh_int   gsn_salvage; 
extern sh_int   gsn_smelt;

extern   sh_int   gsn_backstab;
extern	 sh_int	  gsn_blackjack;
extern   sh_int   gsn_cheap;
extern   sh_int   gsn_circle;
extern   sh_int   gsn_dodge;
extern   sh_int   gsn_duck;
extern   sh_int   gsn_hide;
extern   sh_int   gsn_peek;
extern   sh_int   gsn_pick_lock;
extern   sh_int   gsn_scan;
extern   sh_int   gsn_sneak;
extern   sh_int   gsn_steal;
extern   sh_int   gsn_gouge;
extern   sh_int   gsn_track;
extern   sh_int   gsn_search;
extern   sh_int   gsn_dig;
extern   sh_int   gsn_mount;
extern   sh_int   gsn_bashdoor;
extern   sh_int   gsn_cutdoor;
extern   sh_int   gsn_berserk;
extern   sh_int   gsn_hitall;
extern   sh_int   gsn_pickshiplock;
extern   sh_int   gsn_hijack;
extern   sh_int   gsn_besiege;
extern   sh_int   gsn_researchtarget;
extern   sh_int   gsn_speedload;
extern   sh_int   gsn_meditate;

extern   sh_int   gsn_disarm;
extern   sh_int   gsn_enhanced_damage;
extern   sh_int   gsn_kick;
extern   sh_int   gsn_negotiate;
extern   sh_int   gsn_parry;
extern   sh_int   gsn_rescue;
extern   sh_int   gsn_second_attack;
extern   sh_int   gsn_third_attack;
extern   sh_int   gsn_fourth_attack;
extern   sh_int   gsn_fifth_attack;
extern   sh_int   gsn_dual_wield;
extern   sh_int   gsn_aid;
extern   sh_int   gsn_flushpoison;
extern   sh_int   gsn_makesword;
extern   sh_int   gsn_bind;
extern   sh_int   gsn_makeflamethrower;
extern   sh_int   gsn_makeunarmed;
extern   sh_int   gsn_makeaxe;
extern   sh_int   gsn_makewhip;
extern   sh_int   gsn_makebowcaster;
extern   sh_int   gsn_maketrap;
extern   sh_int   gsn_maketool;
extern   sh_int   gsn_makeslugthrower;
extern   sh_int   gsn_force_alchemy;

/* used to do specific lookups */
extern   sh_int   gsn_first_spell;
extern   sh_int   gsn_first_skill;
extern   sh_int   gsn_first_weapon;
extern   sh_int   gsn_first_tongue;
extern   sh_int   gsn_first_design;
extern   sh_int   gsn_top_sn;

/* spells */
extern   sh_int   gsn_blindness;
extern   sh_int   gsn_charm_person;
extern   sh_int   gsn_aqua_breath;
extern   sh_int   gsn_invis;
extern   sh_int   gsn_mass_invis;
extern   sh_int   gsn_poison;
extern   sh_int   gsn_sleep;
extern   sh_int   gsn_fireball;     
extern   sh_int   gsn_lightning_bolt; 
extern   sh_int   gsn_regeneration; 

extern sh_int gsn_float;
extern sh_int gsn_fly;
extern sh_int gsn_pass_door;
extern sh_int gsn_truesight;
extern sh_int gsn_silvertongue;
extern sh_int gsn_aware;
extern sh_int gsn_aqua_breath;
extern sh_int gsn_dipimmunity;
extern sh_int gsn_scrying;
extern sh_int gsn_detect_traps;
extern sh_int gsn_detect_magic;
extern sh_int gsn_detect_evil;
extern sh_int gsn_detect_hidden;
extern sh_int gsn_detect_invis;
extern sh_int gsn_scrying;
extern sh_int gsn_infrared;
extern sh_int gsn_weaken;
extern sh_int gsn_sanctuary;
extern sh_int gsn_protect;

/* newer attack skills */
extern  sh_int  gsn_claw;
extern   sh_int   gsn_punch;
extern   sh_int   gsn_bash;
extern   sh_int   gsn_stun;
extern   sh_int   gsn_bite;
extern   sh_int   gsn_haymaker;

extern  sh_int  gsn_poison_weapon;
extern   sh_int   gsn_climb;

extern   sh_int   gsn_blasters;
extern   sh_int   gsn_force_pikes;
extern   sh_int   gsn_bowcasters;
extern   sh_int   gsn_lightsabers;
extern   sh_int   gsn_doublelightsabers;
extern   sh_int   gsn_vibro_blades;
extern   sh_int   gsn_whip;
extern   sh_int   gsn_bludgeons;
extern   sh_int   gsn_unarmed;
extern   sh_int   gsn_swords;
extern   sh_int   gsn_slugthrowers;
extern   sh_int   gsn_vibroaxes;
extern   sh_int   gsn_flamethrowers;
extern   sh_int   gsn_flechettes;
extern   sh_int   gsn_scrapattack;

extern  sh_int    gsn_grip;

/* languages */
extern  sh_int       gsn_common;
extern  sh_int       gsn_wookiee;
extern  sh_int       gsn_twilek;
extern  sh_int       gsn_rodian;
extern  sh_int       gsn_hutt;
extern  sh_int       gsn_mon_calamari;
extern  sh_int       gsn_noghri;
extern  sh_int       gsn_gamorrean;
extern  sh_int       gsn_jawa;
extern  sh_int       gsn_adarian;
extern  sh_int       gsn_ewok;
extern  sh_int       gsn_verpine;
extern  sh_int       gsn_defel;
extern  sh_int       gsn_trandoshan;
extern  sh_int       gsn_chadra_fan;
extern  sh_int       gsn_quarren;
extern  sh_int       gsn_duinduogwuin;
extern  sh_int       gsn_borg;
extern  sh_int       gsn_bith;
extern  sh_int       gsn_gotal;
extern  sh_int       gsn_ithorian;
extern  sh_int       gsn_gand;
extern  sh_int       gsn_dug;
extern  sh_int       gsn_ugnaught;
extern  sh_int       gsn_sullustan;
extern  sh_int       gsn_bothan;
extern  sh_int       gsn_gungan;

/* Weather Stuff */
extern		int			weath_unit;
extern		int			rand_factor;
extern		int			climate_factor;
extern		int			neigh_factor;
extern		int			max_vector;
extern	char *	const	temp_settings	[]; /* FB */
extern	char *	const	precip_settings	[];
extern	char *	const	wind_settings	[];
extern	char *	const	preciptemp_msg	[6][6];
extern	char *	const	windtemp_msg	[6][6];
extern	char *	const	precip_msg	[];
extern	char *	const	wind_msg	[];
extern  AREA_DATA *get_area args((char *argument));
/*
 * Utility macros.
 */
#define UMIN(a, b)      ((a) < (b) ? (a) : (b))
#define UMAX(a, b)      ((a) > (b) ? (a) : (b))
#define URANGE(a, b, c)    ((b) < (a) ? (a) : ((b) > (c) ? (c) : (b)))
#define LOWER(c)     ((c) >= 'A' && (c) <= 'Z' ? (c)+'a'-'A' : (c))
#define UPPER(c)     ((c) >= 'a' && (c) <= 'z' ? (c)+'A'-'a' : (c))
#define IS_SET(flag, bit)  ((flag) & (bit))
#define SET_BIT(var, bit)  ((var) |= (bit))
#define REMOVE_BIT(var, bit)  ((var) &= ~(bit))
#define TOGGLE_BIT(var, bit)  ((var) ^= (bit))
#define CLEAR_BITS(var)			((var) = 0)
#define CH(d)        ((d)->original ? (d)->original : (d)->character)

/*
 * Memory allocation macros.
 */
#define CREATE(result, type, number)					\
do											\
{											\
    if (!((result) = (type *) calloc ((number), sizeof(type))))	\
    {											\
	perror("malloc failure");						\
	fprintf(stderr, "Malloc failure @ %s:%d\n", __FILE__, __LINE__ ); \
	abort();									\
    }											\
} while(0)

#define RECREATE(result,type,number)					\
do											\
{											\
    if (!((result) = (type *) realloc ((result), sizeof(type) * (number))))\
    {											\
	perror("realloc failure");						\
	fprintf(stderr, "Realloc failure @ %s:%d\n", __FILE__, __LINE__ ); \
	abort();									\
    }											\
} while(0)


#define DISPOSE(point) 								\
do											\
{											\
  if (!(point))									\
  {											\
	bug( "Freeing null pointer %s:%d", __FILE__, __LINE__ ); 	\
	fprintf( stderr, "DISPOSEing NULL in %s, line %d\n", __FILE__, __LINE__ ); \
  }											\
  else										\
  {											\
     free((point));								\
     (point) = NULL;								\
  }											\
} while(0)

#ifdef HASHSTR
#define STRALLOC(point)		str_alloc((point))
#define QUICKLINK(point)	quick_link((point))
#define QUICKMATCH(p1, p2)	(int) (p1) == (int) (p2)
#define STRFREE(point)								\
do											\
{											\
  if (!(point))									\
  {											\
	bug( "Freeing null pointer %s:%d", __FILE__, __LINE__ ); 	\
	fprintf( stderr, "STRFREEing NULL in %s, line %d\n", __FILE__, __LINE__ ); \
  }											\
  else										\
  {											\
    if (str_free((point))==-1) 						\
       fprintf( stderr, "STRFREEing bad pointer in %s, line %d\n", __FILE__, __LINE__ ); \
    (point) = NULL;									\
  }											\
} while(0)
#else
#define STRALLOC(point)		str_dup((point))
#define QUICKLINK(point)	str_dup((point))
#define QUICKMATCH(p1, p2)	strcmp((p1), (p2)) == 0
#define STRFREE(point)								\
do											\
{											\
  if (!(point))									\
  {											\
	bug( "Freeing null pointer %s:%d", __FILE__, __LINE__ ); 	\
	fprintf( stderr, "STRFREEing NULL in %s, line %d\n", __FILE__, __LINE__ ); \
  }											\
  else										\
  {											\
     free((point));								\
     (point) = NULL;								\
  }											\
} while(0)
#endif

/* double-linked list handling macros -Thoric */
/* Updated by Scion 8/6/1999 */
#define LINK(link, first, last, next, prev)                     	\
do                                                              	\
{                                                               	\
   if ( !(first) )								\
   {                                           				\
      (first) = (link);				                       	\
      (last) = (link);							    	\
   }											\
   else                                                      	\
      (last)->next = (link);			                       	\
   (link)->next = NULL;			                         	\
   if (first == link)								\
      (link)->prev = NULL;							\
   else										\
      (link)->prev = (last);			                       	\
   (last) = (link);				                       	\
} while(0)

#define INSERT(link, insert, first, next, prev)                 \
do                                                              \
{                                                               \
   (link)->prev = (insert)->prev;			                \
   if ( !(insert)->prev )                                       \
      (first) = (link);                                         \
   else                                                         \
      (insert)->prev->next = (link);                            \
   (insert)->prev = (link);                                     \
   (link)->next = (insert);                                     \
} while(0)

#define UNLINK(link, first, last, next, prev)                   	\
do                                                              	\
{                                                               	\
	if ( !(link)->prev )							\
	{			                                    	\
         (first) = (link)->next;			                 	\
	   if ((first))							 	\
	      (first)->prev = NULL;						\
	} 										\
	else										\
	{                                                 		\
         (link)->prev->next = (link)->next;                 	\
	}										\
	if ( !(link)->next ) 							\
	{				                                    \
         (last) = (link)->prev;                 			\
	   if ((last))								\
	      (last)->next = NULL;						\
	} 										\
	else										\
	{                                                    		\
         (link)->next->prev = (link)->prev;                 	\
	}										\
} while(0)

#define CHECK_LINKS(first, last, next, prev, type)    \
do {                       \
  type *ptr, *pptr = NULL;             \
  if ( !(first) && !(last) )              \
    break;                    \
  if ( !(first) )                \
  {                        \
    bug( "CHECK_LINKS: last with NULL first!  %s.",      \
        __STRING(first) );             \
    for ( ptr = (last); ptr->prev; ptr = ptr->prev );    \
    (first) = ptr;                  \
  }                        \
  else if ( !(last) )                  \
  {                        \
    bug( "CHECK_LINKS: first with NULL last!  %s.",      \
        __STRING(first) );             \
    for ( ptr = (first); ptr->next; ptr = ptr->next );      \
    (last) = ptr;                \
  }                        \
  if ( (first) )                 \
  {                        \
    for ( ptr = (first); ptr; ptr = ptr->next )       \
    {                      \
      if ( ptr->prev != pptr )               \
      {                       \
        bug( "CHECK_LINKS(%s): %p:->prev != %p.  Fixing.",  \
            __STRING(first), ptr, pptr );       \
        ptr->prev = pptr;              \
      }                       \
      if ( ptr->prev && ptr->prev->next != ptr )      \
      {                       \
        bug( "CHECK_LINKS(%s): %p:->prev->next != %p.  Fixing.",\
            __STRING(first), ptr, ptr );        \
        ptr->prev->next = ptr;               \
      }                       \
      pptr = ptr;                \
    }                      \
    pptr = NULL;                 \
  }                        \
  if ( (last) )                     \
  {                        \
    for ( ptr = (last); ptr; ptr = ptr->prev )        \
    {                      \
      if ( ptr->next != pptr )               \
      {                       \
        bug( "CHECK_LINKS (%s): %p:->next != %p.  Fixing.", \
            __STRING(first), ptr, pptr );       \
        ptr->next = pptr;              \
      }                       \
      if ( ptr->next && ptr->next->prev != ptr )      \
      {                       \
        bug( "CHECK_LINKS(%s): %p:->next->prev != %p.  Fixing.",\
            __STRING(first), ptr, ptr );        \
        ptr->next->prev = ptr;               \
      }                       \
      pptr = ptr;                \
    }                      \
  }                        \
} while(0)


#define ASSIGN_GSN(gsn, skill)               \
do                      \
{                       \
    if ( ((gsn) = skill_lookup((skill))) == -1 )      \
   fprintf( stderr, "ASSIGN_GSN: Skill %s not found.\n", \
      (skill) );              \
} while(0)

#define CHECK_SUBRESTRICTED(ch)              \
do                      \
{                       \
    if ( (ch)->substate == SUB_RESTRICTED )        \
    {                      \
   send_to_char( "You cannot use this command from within another command.\n\r", ch ); \
   return;                    \
    }                      \
} while(0)


#define ASSIGN_GSN(gsn, skill)               \
do                      \
{                       \
    if ( ((gsn) = skill_lookup((skill))) == -1 )      \
   fprintf( stderr, "ASSIGN_GSN: Skill %s not found.\n", \
      (skill) );              \
} while(0)

#define CHECK_SUBRESTRICTED(ch)              \
do                      \
{                       \
    if ( (ch)->substate == SUB_RESTRICTED )        \
    {                      \
   send_to_char( "You cannot use this command from within another command.\n\r", ch ); \
   return;                    \
    }                      \
} while(0)


/*
 * Character macros.
 */
#define IS_NPC(ch)      (IS_SET((ch)->act, ACT_IS_NPC))
#define IS_IMMORTAL(ch)     (get_trust((ch)) >= LEVEL_IMMORTAL)
#define IS_NEWBIE(ch)     (get_trust((ch)) <= 50)
#define IS_HERO(ch)     (get_trust((ch)) >= LEVEL_HERO)
#define IS_AFFECTED(ch, sn)   (IS_SET((ch)->affected_by, (sn)))
#define HAS_BODYPART(ch, part)   ((ch)->xflags == 0 || IS_SET((ch)->xflags, (part)))

#define IS_GOOD(ch)     ((ch)->alignment >= 350)
#define IS_EVIL(ch)     ((ch)->alignment <= -350)
#define IS_NEUTRAL(ch)     (!IS_GOOD(ch) && !IS_EVIL(ch))
#define IS_DROID(ch)    (is_droid((ch)))

#define IS_AWAKE(ch)    ((ch)->position > POS_SLEEPING)
#define GET_AC(ch)      ( (ch)->armor \
			- ( (ch)->fstyle == STYLE_EVASIVE ? ((ch)->evasive_skill * 2) : 0 ) \
			- ( (ch)->fstyle == STYLE_DEFENSIVE ? (ch)->defensive_skill : 0 ) \
			+ ( (ch)->fstyle == STYLE_OFFENSIVE ? (ch)->offensive_skill : 0 ) \
			+ ( (ch)->fstyle == STYLE_AGRESSIVE ? ((ch)->evasive_skill *2 ): 0 ) \
			- ( (ch)->subclass == SUBCLASS_TANK ? 250 : 0 ) \
			+ ( IS_AWAKE(ch) ? dex_app[get_curr_dex(ch)].defensive : 0 ) \
			- lck_app[get_curr_lck(ch)].luck \
			- ( (ch)->race == RACE_DEFEL  || (ch)->race == RACE_DUINUOGWUIN ? 750 : 0 ) \
			- (ch)->skill_level[COMBAT_ABILITY]/2  \
	                - (((ch)->race == RACE_DUINUOGWUIN && GET_AGE(ch) >=20) ? ( GET_AGE(ch) * 2  ) : 0) \
	                - (((ch)->race == RACE_DUINUOGWUIN && GET_AGE(ch) >=150) ? 250 : 0) \
                        - ( (ch)->subclass == SUBCLASS_MARTIST ? 250 : 0 ))
/*
#define GET_DAMCAP(ch) ((ch)->damcap 					\
			+ 500						\
			- ( (ch)->fstyle == STYLE_EVASIVE ? ((ch)->evasive_skill /10) : 0 ) \
			- ( (ch)->fstyle == STYLE_DEFENSIVE ? ((ch)->defensive_skill /20) : 0 ) \
			+ ( (ch)->fstyle == STYLE_OFFENSIVE ? ((ch)->offensive_skill /20 ): 0 ) \
			+ ( (ch)->fstyle == STYLE_AGRESSIVE ? ((ch)->evasive_skill /10 ): 0 ) \
			+ (ch)->skill_level[COMBAT_ABILITY] * 10	\
			+ (ch)->skill_level[HUNTING_ABILITY] * 7	\
			+ (ch)->skill_level[FORCE_ABILITY] * 2	\
			+ (ch)->skill_level[SMUGGLING_ABILITY] * 3	\
			+ (ch)->skill_level[PILOTING_ABILITY] * 2	\
			+ (ch)->skill_level[ENGINEERING_ABILITY] * 1	\
			+ (ch)->skill_level[DIPLOMACY_ABILITY] * 1)
*/
#define GET_AGE(ch)   ( get_age(ch) )
#define GET_HITROLL(ch)    ((ch)->hitroll              \
			+ ( (ch)->fstyle == STYLE_EVASIVE ? ((ch)->evasive_skill /5) : 0 ) \
			+ ( (ch)->fstyle == STYLE_DEFENSIVE ? ((ch)->defensive_skill /10) : 0 ) \
			- ( (ch)->fstyle == STYLE_OFFENSIVE ? ((ch)->offensive_skill /10 ): 0 ) \
			- ( (ch)->fstyle == STYLE_AGRESSIVE ? ((ch)->evasive_skill /5 ): 0 ) \
                +str_app[get_curr_str(ch)].tohit       \
                +(-1*(dex_app[get_curr_dex(ch)].defensive / 10))       \
                +(2-(abs((ch)->mental_state)/10))      \
                +((ch)->race == RACE_DEFEL ? 15 : 0 ) \
                +(((ch)->race == RACE_DUINUOGWUIN && GET_AGE(ch) >=20) ? ( GET_AGE(ch)/ 4 ) : 0))
#define GET_DAMAGE_RESISTANCE(ch) ((ch)->damage_resistance	\
			+ ( (ch)->subclass == SUBCLASS_TANK ? 25 : 0 ) \
             +(((ch)->race == RACE_DUINUOGWUIN) ? 5 : 0) \
             +(((ch)->race == RACE_DUINUOGWUIN && GET_AGE(ch) >=20) ? 10 : 0) \
             +(((ch)->race == RACE_DUINUOGWUIN && GET_AGE(ch) >=30) ? 10 : 0) \
             +(((ch)->race == RACE_DUINUOGWUIN && GET_AGE(ch) >=40) ? 10 : 0) \
             +(((ch)->race == RACE_DUINUOGWUIN && GET_AGE(ch) >=75) ? 15 : 0) \
             +(((ch)->race == RACE_DUINUOGWUIN && GET_AGE(ch) >=100) ? 15 : 0) \
             +(((ch)->race == RACE_DUINUOGWUIN && GET_AGE(ch) >=150) ? 20 : 0))

#define GET_DAMROLL(ch)    ((ch)->damroll                              \
			- ( (ch)->fstyle == STYLE_EVASIVE ? ((ch)->evasive_skill /5) : 0 ) \
			- ( (ch)->fstyle == STYLE_DEFENSIVE ? ((ch)->defensive_skill /10) : 0 ) \
			+ ( (ch)->fstyle == STYLE_OFFENSIVE ? ((ch)->offensive_skill /10 ): 0 ) \
			+ ( (ch)->fstyle == STYLE_AGRESSIVE ? ((ch)->evasive_skill /5 ): 0 ) \
                +str_app[get_curr_str(ch)].todam       \
                +(((ch)->mental_state > 5 && (ch)->mental_state < 15) ? 1 : 0) \
                +(((ch)->race == RACE_DEFEL || (ch)->race == RACE_DUINUOGWUIN) ? 10 : 0 ) \
                +(((ch)->race == RACE_DUINUOGWUIN && GET_AGE(ch) >=20) ? ( GET_AGE(ch)/ 3 ) : 0))

#define IS_OUTSIDE(ch)     (!IS_SET(                \
                (ch)->in_room->room_flags,          \
                ROOM_INDOORS) && !IS_SET(               \
                (ch)->in_room->room_flags,              \
                ROOM_SPACECRAFT) )

#define NO_WEATHER_SECT(sect)  (  sect == SECT_INSIDE || 	           \
				  sect == SECT_UNDERWATER ||               \
                                  sect == SECT_OCEANFLOOR ||               \
                                  sect == SECT_UNDERGROUND ||              \
                                  sect == SECT_FIRE ||                     \
                                  sect == SECT_ICE  ||                     \
                                  sect == SECT_ACID   )

#define IS_DRUNK(ch, drunk)     (number_percent() < \
                 ( (ch)->pcdata->condition[COND_DRUNK] \
            * 2 / (drunk) ) )

#define IS_CLANNED(ch)     (!IS_NPC((ch))              \
            && (ch)->pcdata->clan             )

#define WAIT_STATE(ch, npulse)   ((ch)->wait = UMAX((ch)->wait, (npulse)))


#define EXIT(ch, door)     ( get_exit( (ch)->in_room, door ) )

#define CAN_GO(ch, door)   (EXIT((ch),(door))          \
            && (EXIT((ch),(door))->to_room != NULL)  \
                           && !IS_SET(EXIT((ch), (door))->exit_info, EX_CLOSED))

#define IS_VALID_SN(sn)    ( (sn) >=0 && (sn) < MAX_SKILL           \
            && skill_table[(sn)]            \
            && skill_table[(sn)]->name )

#define IS_VALID_HERB(sn)  ( (sn) >=0 && (sn) < MAX_HERB         \
            && herb_table[(sn)]             \
            && herb_table[(sn)]->name )

#define IS_VALID_EXPLOSIVE(sn) ( (sn) >= 0 && (sn) < MAX_EXPLOSIVE \
            && explosive_table[(sn)]        \
            && explosive_table[(sn)]->name )

#define IS_VALID_MEDICINE(sn) ( (sn) >= 0 && (sn) < MAX_MEDICINE \
            && medicine_table[(sn)] \
            && medicine_table[(sn)]->name )

#define SPELL_FLAG(skill, flag)  ( IS_SET((skill)->flags, (flag)) )
#define SPELL_DAMAGE(skill)   ( ((skill)->flags     ) & 7 )
#define SPELL_ACTION(skill)   ( ((skill)->flags >> 3) & 7 )
#define SPELL_CLASS(skill) ( ((skill)->flags >> 6) & 7 )
#define SPELL_POWER(skill) ( ((skill)->flags >> 9) & 3 )
#define SET_SDAM(skill, val)  ( (skill)->flags =  ((skill)->flags & SDAM_MASK) + ((val) & 7) )
#define SET_SACT(skill, val)  ( (skill)->flags =  ((skill)->flags & SACT_MASK) + (((val) & 7) << 3) )
#define SET_SCLA(skill, val)  ( (skill)->flags =  ((skill)->flags & SCLA_MASK) + (((val) & 7) << 6) )
#define SET_SPOW(skill, val)  ( (skill)->flags =  ((skill)->flags & SPOW_MASK) + (((val) & 3) << 9) )

/* Retired and guest imms. */
#define IS_RETIRED(ch) (ch->pcdata && IS_SET(ch->pcdata->flags,PCFLAG_RETIRED))
#define IS_GUEST(ch) (ch->pcdata && IS_SET(ch->pcdata->flags,PCFLAG_GUEST))

/* RIS by gsn lookups. -- Altrag.
   Will need to add some || stuff for spells that need a special GSN. */

#define IS_FIRE(dt)     ( ( IS_VALID_SN(dt) &&            \
            SPELL_DAMAGE(skill_table[(dt)]) == SD_FIRE )  \
         || ( IS_VALID_EXPLOSIVE(dt) && SPELL_DAMAGE(explosive_table[(dt)]) == SD_FIRE )   )
#define IS_COLD(dt)     ( ( IS_VALID_SN(dt) &&            \
            SPELL_DAMAGE(skill_table[(dt)]) == SD_COLD )  \
         || ( IS_VALID_EXPLOSIVE(dt) && SPELL_DAMAGE(explosive_table[(dt)]) == SD_COLD )   )
#define IS_ACID(dt)     ( (IS_VALID_SN(dt) &&            \
            SPELL_DAMAGE(skill_table[(dt)]) == SD_ACID ) \
         || ( IS_VALID_EXPLOSIVE(dt) && SPELL_DAMAGE(explosive_table[(dt)]) == SD_ACID )   )
#define IS_ELECTRICITY(dt) ( ( IS_VALID_SN(dt) &&            \
            SPELL_DAMAGE(skill_table[(dt)]) == SD_ELECTRICITY ) \
         || ( IS_VALID_EXPLOSIVE(dt) && SPELL_DAMAGE(explosive_table[(dt)]) == SD_ELECTRICITY )   )

#define IS_ENERGY(dt)     (  ( IS_VALID_SN(dt) &&            \
            SPELL_DAMAGE(skill_table[(dt)]) == SD_ENERGY )   \
         || ( IS_VALID_EXPLOSIVE(dt) && SPELL_DAMAGE(explosive_table[(dt)]) == SD_ENERGY )   )
#define IS_DRAIN(dt)   (  ( IS_VALID_SN(dt) &&            \
            SPELL_DAMAGE(skill_table[(dt)]) == SD_DRAIN ) \
         || ( IS_VALID_EXPLOSIVE(dt) && SPELL_DAMAGE(explosive_table[(dt)]) == SD_DRAIN )   )

#define IS_POISON(dt)    (  ( IS_VALID_SN(dt) &&            \
            SPELL_DAMAGE(skill_table[(dt)]) == SD_POISON ) \
       || ( IS_VALID_EXPLOSIVE(dt) && SPELL_DAMAGE(explosive_table[(dt)]) == SD_POISON )   )

#define NOT_AUTHED(ch)     (!IS_NPC(ch) && ch->pcdata->auth_state <= 3  \
               && IS_SET(ch->pcdata->flags, PCFLAG_UNAUTHED) )

#define IS_WAITING_FOR_AUTH(ch) (!IS_NPC(ch) && ch->desc         \
               && ch->pcdata->auth_state == 1           \
               && IS_SET(ch->pcdata->flags, PCFLAG_UNAUTHED) ) 

/*
 * Object macros.
 */
#define CAN_WEAR(obj, part)   (IS_SET((obj)->wear_flags,  (part)))
#define IS_OBJ_STAT(obj, stat)   (IS_SET((obj)->extra_flags, (stat)))



/*
 * Description macros.
 */

#define PERS(ch, looker)   ( can_see( (looker), (ch) ) ?    \
            (IS_NPC(ch) ? (ch)->short_descr \
            : NAME(ch)) : "Someone" )
            
#define log_string( txt )  ( log_string_plus( (txt), LOG_NORMAL, LEVEL_LOG ) )


/*
 * Structure for a command in the command lookup table.
 */
struct   cmd_type
{
    CMDTYPE *     next;
    char *     name;
    DO_FUN *      do_fun;
    sh_int     position;
    sh_int     level;
    sh_int     log;
    sh_int     category;
    struct     timerset userec;
};

typedef enum
{
  CMD_GENERIC, CMD_MOVEMENT, CMD_COMBAT, CMD_INFO, CMD_SKILL, CMD_VEHICLE, CMD_MPCOMMAND,
  CMD_IMMORTAL, CMD_CLAN
} cmd_categories;

#define MAX_CMD_CATEGORY CMD_CLAN

/*
 * Structure for a social in the socials table.
 */
struct   social_type
{
    SOCIALTYPE *  next;
    char *     name;
    char *     char_no_arg;
    char *     others_no_arg;
    char *     char_found;
    char *     others_found;
    char *     vict_found;
    char *     char_auto;
    char *     others_auto;
};



/*
 * Global constants.
 */
extern  time_t last_restore_all_time;
extern  time_t boot_time;  /* this should be moved down */
extern  HOUR_MIN_SEC * set_boot_time; 
extern  struct  tm *new_boot_time;
extern  time_t new_boot_time_t;

extern   const struct   str_app_type   str_app     [41];
extern   const struct   int_app_type   int_app     [41];
extern   const struct   wis_app_type   wis_app     [41];
extern   const struct   dex_app_type   dex_app     [41];
extern   const struct   con_app_type   con_app     [41];
extern   const struct   cha_app_type   cha_app     [41];
extern  const  struct   lck_app_type   lck_app     [41];
extern  const  struct   frc_app_type   frc_app     [41];

extern   const struct   liq_type liq_table   [LIQ_MAX];
extern   char *   const       attack_table   [WEAPON_MAX];
extern   char *  const           ability_name   [MAX_ABILITY];
extern   char *   const       class_name     [CLASS_MAX];
extern   char *   const skill_tname [];
extern   sh_int   const movement_loss  [SECT_MAX];
extern   char *   const dir_name [];
extern   char *   const where_name  [];
extern   const sh_int   rev_dir     [];
extern   const int   trap_door   [];
extern   char *   const r_flags     [];
extern   char *   const w_flags     [];
extern   char *   const l_flags     [];
extern   char *   const o_flags     [];
extern   char *   const a_flags     [];
extern   char *   const o_types     [];
extern   char *   const a_types     [];
extern   char *   const act_flags   [];
extern  char *  const   planet_flags    [];
extern  char *  const   weapon_table    [WEAPON_MAX];
extern  char *  const   spice_table     [];
extern   char *   const plr_flags   [];
extern   char *   const pc_flags [];
extern   char *   const trap_flags  [];
extern   char *   const ris_flags   [];
extern   char *   const trig_flags  [];
extern   char *   const part_flags  [];
extern   char *   const npc_race [];
extern   char *   const defense_flags  [];
extern   char *   const attack_flags   [];
extern   char *   const area_flags  [];
extern   char *   const trigger_flags [];
extern   int   const lang_array      [];
extern   char *   const lang_names      [];

/*
 * Global variables.
 */
extern   int   numobjsloaded;
extern   int   nummobsloaded;
extern   int   physicalobjects;
extern   int   num_descriptors;
extern   struct   system_data    sysdata;
extern   int   top_sn;
extern   int   top_vroom;
extern   int   top_herb;
extern   int   top_explosive;
extern   int   top_medicine;

extern      CMDTYPE       *   command_hash   [126];

extern      SKILLTYPE     *   skill_table [MAX_SKILL];
extern      SOCIALTYPE    *   social_index   [27];
extern      CHAR_DATA     *   cur_char;
extern      ROOM_INDEX_DATA     *   cur_room;
extern      bool        cur_char_died;
extern      ch_ret         global_retcode;
extern      SKILLTYPE     *   herb_table  [MAX_HERB];
extern      SKILLTYPE     *   explosive_table[MAX_EXPLOSIVE];
extern      SKILLTYPE     *   medicine_table[MAX_MEDICINE];

extern      int         cur_obj;
extern      int         cur_obj_serial;
extern      bool        cur_obj_extracted;
extern      obj_ret        global_objcode;

extern HELP_DATA *motd;
extern HELP_DATA *greeting;
extern HELP_DATA *diemsg;

extern      HELP_DATA     *   first_help;
extern      HELP_DATA     *   last_help;
extern      SHOP_DATA     *   first_shop;
extern      SHOP_DATA     *   last_shop;
extern      REPAIR_DATA   *   first_repair;
extern      REPAIR_DATA   *   last_repair;

extern      BAN_DATA   *   first_ban;
extern      BAN_DATA   *   last_ban;
extern      CHAR_DATA     *   first_char;
extern      CHAR_DATA     *   last_char;
extern      DESCRIPTOR_DATA   *  first_descriptor;
extern      DESCRIPTOR_DATA   *  last_descriptor;
extern      BOARD_DATA    *   first_board;
extern      BOARD_DATA    *   last_board;
extern      OBJ_DATA   *   first_object;
extern      OBJ_DATA   *   last_object;
extern      CLAN_DATA     *   first_clan;
extern      CLAN_DATA     *   last_clan;
extern      CLAN_DATA     *   republic_clan;
extern      CLAN_DATA     *   empire_clan;
extern      GUARD_DATA    *   first_guard;
extern      GUARD_DATA    *   last_guard;
extern          SHIP_DATA         *     first_ship;
extern          SHIP_DATA         *     last_ship;
extern          SPACE_DATA        *     first_starsystem;
extern          SPACE_DATA        *     last_starsystem;
extern          PLANET_DATA       *     first_planet;
extern          PLANET_DATA       *     last_planet;
extern          BOUNTY_DATA       *     first_bounty;
extern          BOUNTY_DATA       *     last_bounty;
extern          BOUNTY_DATA       *     first_disintigration;
extern          BOUNTY_DATA       *     last_disintigration;
extern      AREA_DATA     *   first_area;
extern      AREA_DATA     *   last_area;
extern      AREA_DATA     *   first_build;
extern      AREA_DATA     *   last_build;
extern      AREA_DATA     *   first_asort;
extern      AREA_DATA     *   last_asort;
extern      AREA_DATA     *   first_bsort;
extern      AREA_DATA     *   last_bsort;
/*
extern      GOD_DATA   *   first_imm;
extern      GOD_DATA   *   last_imm;
*/
extern      TELEPORT_DATA    *   first_teleport;
extern      TELEPORT_DATA    *   last_teleport;
extern      OBJ_DATA   *   extracted_obj_queue;
extern      EXTRACT_CHAR_DATA *  extracted_char_queue;
extern      OBJ_DATA   *   save_equipment[MAX_WEAR][MAX_LAYERS];
extern      CHAR_DATA     *   quitting_char;
extern      CHAR_DATA     *   loading_char;
extern      CHAR_DATA     *   saving_char;
extern      OBJ_DATA   *   all_obj;

extern      char        bug_buf     [];
extern      time_t         current_time;
extern      bool        fLogAll;
extern      FILE *         fpReserve;
extern      FILE *         fpLOG;
extern      char        log_buf     [];
extern      TIME_INFO_DATA    time_info;
extern      WEATHER_DATA      weather_info;

extern          AUCTION_DATA      *     auction;
extern      struct act_prog_data *  mob_act_list;
/* Book Capitalization Function */
extern      void bookcap(char *s1);
extern      char * const subclasses[SUBCLASS_MAX];
extern      HOME_DATA *first_home;
extern      HOME_DATA *last_home;

/*
 * Command functions.
 * Defined in act_*.c (mostly).
 */

/* Raijen's Addition Section*/

DECLARE_DO_FUN( do_iooc );
DECLARE_DO_FUN( do_infochan );

/* Rewritten by Lajos */
DECLARE_DO_FUN( do_demote );
DECLARE_DO_FUN( do_promote );
DECLARE_DO_FUN( do_setrank );
DECLARE_DO_FUN( do_roster );
DECLARE_DO_FUN( do_reset_all_ships );      /* Simple command to reset ships, good for pwipe. */

DECLARE_SPELL_FUN(   spell_disabled   );
DECLARE_DO_FUN( do_disabled );

DECLARE_DO_FUN( do_load_cargo ); //cargo shit
DECLARE_DO_FUN( do_unload_cargo ); //cargo shit
DECLARE_DO_FUN( do_imports ); //cargo shit

DECLARE_DO_FUN( do_deleteship); //for killing ships

DECLARE_DO_FUN( do_slice ); //blademasters slice
DECLARE_DO_FUN( do_freeships );
DECLARE_DO_FUN( do_spar );
DECLARE_DO_FUN( do_subclass );
DECLARE_DO_FUN( do_style );
DECLARE_DO_FUN( do_smite );
DECLARE_DO_FUN( do_forsake );
DECLARE_DO_FUN( do_stupid );

DECLARE_DO_FUN( do_toggleut );
DECLARE_DO_FUN( do_togglenh );
DECLARE_SPELL_FUN(   spell_frostball    );
DECLARE_DO_FUN( do_mpaward); //in mud_comm.c with MPGAIN
DECLARE_DO_FUN(   do_slash     ); //dragon's slash
DECLARE_DO_FUN(   do_newscore ); // to keep the new score in case some ppl _WANT_ to kill their bandwidth
DECLARE_DO_FUN( do_dbreath);
DECLARE_SPELL_FUN(   spell_darkmatter   );
DECLARE_DO_FUN( do_version);
DECLARE_DO_FUN( do_viewskills);
DECLARE_DO_FUN( do_scrapattack);
DECLARE_DO_FUN( do_remoteopenbay);
DECLARE_DO_FUN( do_interdict);
DECLARE_DO_FUN( do_antirestore);
DECLARE_DO_FUN( do_qpbuy);
DECLARE_DO_FUN( do_award);
DECLARE_DO_FUN( do_mpbounty ); /* For Soul's prog to give players bounty levels */
DECLARE_DO_FUN( do_mpdatajack ); /* For Soul's datajack wearloc install */


DECLARE_DO_FUN( do_overthrow  	);
DECLARE_DO_FUN( do_abdicate   	);
DECLARE_DO_FUN( do_besiege 	);
DECLARE_DO_FUN( do_docking 	);
DECLARE_DO_FUN( do_detach  	);
DECLARE_DO_FUN( do_alias  	);
DECLARE_DO_FUN( do_rembounty	);
DECLARE_DO_FUN( do_saveall	);
DECLARE_DO_FUN( do_selfdestruct	); /* Self destruct rewritten by Lajos */

/* these added by shriak*/

DECLARE_DO_FUN( do_connect);
DECLARE_DO_FUN( do_transship);
DECLARE_DO_FUN( do_delclan );
/* Modules fixed by Lajos */
DECLARE_DO_FUN( do_install_module );
DECLARE_DO_FUN( do_remove_module );
DECLARE_DO_FUN( do_show_modules );
/*end added by shriak*/

/* ARCTURUS' ADDITIONS */
DECLARE_DO_FUN( do_flushpoison );
DECLARE_DO_FUN( do_reset_age );
DECLARE_DO_FUN( do_bind );
DECLARE_DO_FUN( do_unbind );
DECLARE_DO_FUN( do_overdrive );
DECLARE_DO_FUN( do_burn );
DECLARE_DO_FUN( do_sabotage );
DECLARE_DO_FUN( do_linklaser );
DECLARE_DO_FUN( do_unlinklaser );
DECLARE_DO_FUN( do_redirect );
DECLARE_DO_FUN( do_endsimulator ); /* Written by Ackbar, added by Arcturus */
DECLARE_DO_FUN( do_inoculate );
DECLARE_DO_FUN( do_loadinoculator );
DECLARE_DO_FUN( do_concentrate );
DECLARE_DO_FUN( do_changes );
DECLARE_DO_FUN( do_mix );
DECLARE_DO_FUN( do_cloak );
DECLARE_DO_FUN( do_setweather ); /* From SMAUG */
DECLARE_DO_FUN( do_showweather ); /* From SMAUG */
DECLARE_DO_FUN( do_climate );    /* From Smaug */
DECLARE_DO_FUN( do_loremedicine );
DECLARE_DO_FUN( do_researchtarget );
DECLARE_DO_FUN( do_peek );
DECLARE_DO_FUN( do_palm );
DECLARE_DO_FUN( do_tuck );
DECLARE_DO_FUN( do_oldchanges );
DECLARE_DO_FUN( do_clansellship );
DECLARE_DO_FUN( do_subclasses );
DECLARE_DO_FUN( do_embed_comlink );
DECLARE_DO_FUN( do_seal );
DECLARE_DO_FUN( do_slide );
DECLARE_DO_FUN( do_chandelle );
DECLARE_DO_FUN( do_resethome ); /* Shiro requested it. */
DECLARE_DO_FUN( do_transmit );  /* For comlink Frequency Stuff */
DECLARE_DO_FUN( do_tune );      /* For Comlink Frequency Stuff */
DECLARE_DO_FUN( do_frequency );
DECLARE_DO_FUN( do_bandwidth );
DECLARE_DO_FUN( do_dieroll );
DECLARE_DO_FUN( do_initialize_cpolitics ); /* New Politics Algorithm */
DECLARE_DO_FUN( do_init_all_cpolitics );   /* New Politics Algorithm */
DECLARE_DO_FUN( do_shownewpol );           /* New Politics Algorithm */
DECLARE_DO_FUN( do_politics );             /* New Politics Algorithm */
DECLARE_DO_FUN( do_setpolitics );          /* New Politics Algorithm */
DECLARE_DO_FUN( do_myclan );
DECLARE_DO_FUN( do_holster );
DECLARE_DO_FUN( do_draw );
DECLARE_DO_FUN( do_policy );
DECLARE_DO_FUN( do_mp_bopen_passage );
DECLARE_DO_FUN( do_mp_bclose_passage );
DECLARE_DO_FUN( do_makehelp );             /* Make a web help database */
DECLARE_DO_FUN( do_mp_cast ); /* Casting for mobprogs! As opposed to simple feels. */
DECLARE_DO_FUN( do_toggleimm ); /* for marking immortal alts */
DECLARE_DO_FUN( do_roll );    /* For rolling cigars */
DECLARE_DO_FUN( do_pctalk );  /* For player council */
DECLARE_DO_FUN( do_ultalk );  /* Rehash of Raijen's ultalk. */
DECLARE_DO_FUN( do_ranks );  
DECLARE_DO_FUN( do_repair_droid );
DECLARE_DO_FUN( do_haymaker );
DECLARE_DO_FUN( do_init_rosters );
DECLARE_DO_FUN( do_fix_clan_membership );
DECLARE_DO_FUN( do_remove_roster );
DECLARE_DO_FUN( do_battlecry );
DECLARE_DO_FUN( do_plot );
DECLARE_DO_FUN( do_sinfo );
DECLARE_DO_FUN( do_fix_ranks );
DECLARE_DO_FUN( do_cargo );
DECLARE_DO_FUN( do_setcargo );
DECLARE_DO_FUN( do_makecargo );
DECLARE_DO_FUN( do_reset_cargo );
DECLARE_DO_FUN( do_show_cargo );
DECLARE_DO_FUN( do_spray );
DECLARE_DO_FUN( do_revive );
DECLARE_DO_FUN( do_watch );
DECLARE_DO_FUN( do_weaponfamilies );
DECLARE_DO_FUN( do_weapons );
DECLARE_DO_FUN( do_makeweapon );
DECLARE_DO_FUN( do_setweapon );
DECLARE_DO_FUN( do_reload );
DECLARE_DO_FUN( do_show_weapon );
DECLARE_DO_FUN( do_weapon_info );
DECLARE_DO_FUN( do_attack_progression );
DECLARE_DO_FUN( do_reset_all_homes );
DECLARE_DO_FUN( do_setrace );
DECLARE_DO_FUN( do_makerace );
DECLARE_DO_FUN( do_initialize_homes );
DECLARE_DO_FUN( do_homes );
DECLARE_DO_FUN( do_races );       
DECLARE_DO_FUN( do_makehome );
DECLARE_DO_FUN( do_sethome );
DECLARE_DO_FUN( do_profile );
DECLARE_DO_FUN( do_trigger );
DECLARE_DO_FUN( do_check_detonator );
DECLARE_DO_FUN( do_dismiss );
DECLARE_DO_FUN( do_craft_weapon );
DECLARE_DO_FUN( do_show_schematic );
DECLARE_DO_FUN( do_setschematic );
DECLARE_DO_FUN( do_makeschematic );
DECLARE_DO_FUN( do_makeclip );
DECLARE_DO_FUN( do_keytypes );
DECLARE_DO_FUN( do_prepship );
DECLARE_DO_FUN( do_togglesimulator );
DECLARE_DO_FUN( do_remoteclosebay );
DECLARE_DO_FUN( do_craft_item );
DECLARE_DO_FUN( do_swap_abilities );
DECLARE_DO_FUN( do_dupe_mods ); /* ship mods */
DECLARE_DO_FUN( do_craft_menu );
DECLARE_DO_FUN( do_showplanet ); /*Pre-existing I think BUUUUT it wasn't complete or enabled. */
DECLARE_DO_FUN( do_schematic_info );
DECLARE_DO_FUN( do_setwiztitle );
DECLARE_DO_FUN( do_bombard );
DECLARE_DO_FUN( do_trap );
DECLARE_DO_FUN( do_salvage );
DECLARE_DO_FUN( do_mpsleep );
DECLARE_DO_FUN( do_find_schematic );
DECLARE_DO_FUN( do_break );
DECLARE_DO_FUN( do_slot_skills ); /* Command to automatically slot skills. Slots under 1000 that are non-zero remain unchanged. */
DECLARE_DO_FUN( do_fix_skills );
DECLARE_DO_FUN( do_slot_lookup );

/* I've gone soft, I'm actually making commands that make OLC building easier.
 * -Arcturus
 */
DECLARE_DO_FUN( do_affecttypes );          /* For Builders... */
DECLARE_DO_FUN( do_affectedtypes );        /* For Builders... */
DECLARE_DO_FUN( do_itemtypes );            /* For Builders... */
DECLARE_DO_FUN( do_viptypes );             /* For Builders... */
DECLARE_DO_FUN( do_exitflags );            /* For Builders... */
DECLARE_DO_FUN( do_weapon_flags );         /* For Builders... */
DECLARE_DO_FUN( do_component_flags );      /* For Builders... */
DECLARE_DO_FUN( do_obj_flags );            /* For Builders... */
DECLARE_DO_FUN( do_wearlocs );             /* For Builders... */
DECLARE_DO_FUN( do_trapflags );            /* For Builders... */
DECLARE_DO_FUN( do_traptypes );            /* For Builders... */
DECLARE_DO_FUN( do_trapmechanisms);        /* For Builders... */
DECLARE_DO_FUN( do_trigtypes );            /* For Builders... */
DECLARE_DO_FUN( do_fflags );               /* For Builders... */
DECLARE_DO_FUN( do_cflags );               /* For Builders... */
DECLARE_DO_FUN( do_triggers );             /* For Builders... */
DECLARE_DO_FUN( do_schematic_flags );      /* For Builders... */
DECLARE_DO_FUN( do_progtypes );           /* For Builders... */

/*
 * -Lajos
 */
DECLARE_DO_FUN( do_account_ban ); 
DECLARE_DO_FUN( do_account_credit );
DECLARE_DO_FUN( do_account_info ); 
DECLARE_DO_FUN( do_account_newbie_ban );
DECLARE_DO_FUN( do_account_unban );
DECLARE_DO_FUN( do_account_silence );
DECLARE_DO_FUN( do_account_unsilence );
DECLARE_DO_FUN( do_show_account); 

DECLARE_SPELL_FUN( spell_biological );
DECLARE_SPELL_FUN( spell_mechanical );
DECLARE_SPELL_FUN( medicine_cure_poison );
DECLARE_SPELL_FUN( medicine_cure_blindness );
DECLARE_SPELL_FUN( medicine_revitalize );
DECLARE_SPELL_FUN( medicine_adrenaline );
DECLARE_SPELL_FUN( medicine_dryout );
DECLARE_SPELL_FUN( medicine_sleep );
 
//below by ezekiel
DECLARE_DO_FUN( do_lagout );

DECLARE_DO_FUN( do_refuel );
DECLARE_DO_FUN( do_setplanet );
DECLARE_DO_FUN( do_makeplanet );
DECLARE_DO_FUN( do_planets );
DECLARE_DO_FUN( do_teach );
DECLARE_DO_FUN( do_gather_intelligence );
DECLARE_DO_FUN( do_add_patrol );
DECLARE_DO_FUN( do_elite_patrol );
DECLARE_DO_FUN( do_special_forces );
DECLARE_DO_FUN( do_jail );
DECLARE_DO_FUN( do_elite_guard );
DECLARE_DO_FUN( do_smalltalk );
DECLARE_DO_FUN( do_propeganda );
DECLARE_DO_FUN( do_bribe );
DECLARE_DO_FUN( do_seduce );
DECLARE_DO_FUN( do_mass_propeganda );
DECLARE_DO_FUN( do_copyship  );
DECLARE_DO_FUN( do_sound  );
DECLARE_DO_FUN( do_autopilot  );
DECLARE_DO_FUN( do_allspeeders  );
DECLARE_DO_FUN( do_speeders  );
DECLARE_DO_FUN( do_suicide  );
DECLARE_DO_FUN( do_gain  );
DECLARE_DO_FUN( do_train  );
DECLARE_DO_FUN( do_beg  );
DECLARE_DO_FUN( do_bank  );
DECLARE_DO_FUN( do_hijack  );
DECLARE_DO_FUN( do_pickshiplock  );
DECLARE_DO_FUN( do_shiptalk  );
DECLARE_DO_FUN( do_clone  );
DECLARE_DO_FUN( do_systemtalk );
DECLARE_DO_FUN( do_spacetalk );
DECLARE_DO_FUN( do_hail );
DECLARE_DO_FUN( do_allships );
DECLARE_DO_FUN( do_empower );
DECLARE_DO_FUN( do_capture );
DECLARE_DO_FUN( do_arm );
DECLARE_DO_FUN( do_chaff );
DECLARE_DO_FUN( do_clan_donate );
DECLARE_DO_FUN( do_clan_withdraw );
DECLARE_DO_FUN( do_drive );
DECLARE_DO_FUN( do_setblaster );
DECLARE_DO_FUN( do_ammo );
DECLARE_DO_FUN( do_takedrug );
DECLARE_DO_FUN( do_use ); 
DECLARE_DO_FUN( do_enlist );
DECLARE_DO_FUN( do_resign );
DECLARE_DO_FUN( do_pluogus );
DECLARE_DO_FUN( do_tractorbeam );
DECLARE_DO_FUN( do_gemcutting );
DECLARE_DO_FUN( do_reinforcements );
DECLARE_DO_FUN( do_postguard );
DECLARE_DO_FUN( do_torture );
DECLARE_DO_FUN( do_snipe );
DECLARE_DO_FUN( do_throw );
DECLARE_DO_FUN( do_disguise );
DECLARE_DO_FUN( do_mine );
DECLARE_DO_FUN( do_first_aid);
DECLARE_DO_FUN( do_repairitem );
DECLARE_DO_FUN( do_makespice );
DECLARE_DO_FUN( do_closebay );
DECLARE_DO_FUN( do_openbay );
DECLARE_DO_FUN( do_autotrack );
DECLARE_DO_FUN( do_tractorbeam ); 
DECLARE_DO_FUN( do_radar );
DECLARE_DO_FUN( do_recall ); 
DECLARE_DO_FUN( do_buyship );
DECLARE_DO_FUN( do_buyhome );
DECLARE_DO_FUN( do_sellhome );
DECLARE_DO_FUN(   do_installmodule );
DECLARE_DO_FUN( do_clanbuyship );
DECLARE_DO_FUN( do_sellship );
DECLARE_DO_FUN( do_autorecharge );
DECLARE_DO_FUN( do_openhatch );
DECLARE_DO_FUN( do_closehatch );
DECLARE_DO_FUN( do_status );
DECLARE_DO_FUN( do_info );
DECLARE_DO_FUN( do_hyperspace );
DECLARE_DO_FUN( do_target );
DECLARE_DO_FUN( do_fire );
DECLARE_DO_FUN( do_calculate );
DECLARE_DO_FUN( do_recharge );
DECLARE_DO_FUN( do_repairship );
DECLARE_DO_FUN( do_addpilot );
DECLARE_DO_FUN( do_rempilot);
DECLARE_DO_FUN( do_trajectory );
DECLARE_DO_FUN( do_accelerate );
DECLARE_DO_FUN( do_launch );
DECLARE_DO_FUN( do_land );
DECLARE_DO_FUN( do_leaveship ); 
DECLARE_DO_FUN( do_setstarsystem );
DECLARE_DO_FUN( do_makestarsystem );
DECLARE_DO_FUN( do_starsystems ); 
DECLARE_DO_FUN( do_showstarsystem );
DECLARE_DO_FUN( skill_notfound   );
DECLARE_DO_FUN( do_aassign );
DECLARE_DO_FUN( do_addbounty    );
DECLARE_DO_FUN( do_vassign      );
DECLARE_DO_FUN( do_rassign      );
DECLARE_DO_FUN( do_massign      );
DECLARE_DO_FUN( do_oassign      );
DECLARE_DO_FUN(   do_advance  );
DECLARE_DO_FUN( do_affected     );
DECLARE_DO_FUN( do_afk          );
DECLARE_DO_FUN(   do_aid      );
DECLARE_DO_FUN(   do_allow );
DECLARE_DO_FUN( do_ansi    );
DECLARE_DO_FUN(   do_answer   );
DECLARE_DO_FUN( do_apply   );
DECLARE_DO_FUN(   do_appraise );
DECLARE_DO_FUN(   do_areas );
DECLARE_DO_FUN( do_aset    );
DECLARE_DO_FUN(   do_ask      );
DECLARE_DO_FUN( do_astat   );
DECLARE_DO_FUN(   do_at    );
DECLARE_DO_FUN(   do_auction  );
DECLARE_DO_FUN( do_authorize  );
DECLARE_DO_FUN(   do_backstab );
DECLARE_DO_FUN(	do_blackjack	);
DECLARE_DO_FUN(   do_balzhur  );
DECLARE_DO_FUN(   do_bamfin   );
DECLARE_DO_FUN(   do_bamfout  );
DECLARE_DO_FUN(   do_ban      );
DECLARE_DO_FUN(   do_bash     );
DECLARE_DO_FUN( do_bashdoor     );
DECLARE_DO_FUN( do_cutdoor );
DECLARE_DO_FUN( do_beep         );
DECLARE_DO_FUN( do_berserk );
DECLARE_DO_FUN( do_bestow  );
DECLARE_DO_FUN( do_bestowarea );
DECLARE_DO_FUN(   do_bio      );
DECLARE_DO_FUN(   do_bite     );
DECLARE_DO_FUN( do_board        );
DECLARE_DO_FUN( do_boards  );
DECLARE_DO_FUN( do_bodybag );
DECLARE_DO_FUN( do_bounties     );
DECLARE_DO_FUN( do_bset    );
DECLARE_DO_FUN( do_bstat   );
DECLARE_DO_FUN(   do_bug      );
DECLARE_DO_FUN( do_bury    );
DECLARE_DO_FUN(   do_buy      );
DECLARE_DO_FUN(   do_cast     );
DECLARE_DO_FUN(   do_cedit );
DECLARE_DO_FUN(   do_channels );
DECLARE_DO_FUN(   do_chat     );
DECLARE_DO_FUN(   do_ooc      );
DECLARE_DO_FUN( do_cheap   );
DECLARE_DO_FUN(   do_check_vnums  );
DECLARE_DO_FUN( do_circle  );
DECLARE_DO_FUN(   do_clans );
DECLARE_DO_FUN( do_ships        );
DECLARE_DO_FUN(   do_clantalk );
DECLARE_DO_FUN(   do_claw     );
DECLARE_DO_FUN(   do_climb );
DECLARE_DO_FUN(   do_close );
DECLARE_DO_FUN(   do_cmdtable );
DECLARE_DO_FUN(   do_cmenu );
DECLARE_DO_FUN(   do_commands );
DECLARE_DO_FUN(   do_comment  );
DECLARE_DO_FUN(   do_compare  );
DECLARE_DO_FUN(   do_config   );
DECLARE_DO_FUN(   do_consider );
DECLARE_DO_FUN( do_copyover   );
DECLARE_DO_FUN( do_senate  );
DECLARE_DO_FUN( do_addsenator );
DECLARE_DO_FUN( do_remsenator );
DECLARE_DO_FUN( do_credits );
DECLARE_DO_FUN(   do_cset     );
DECLARE_DO_FUN( do_deities );
DECLARE_DO_FUN( do_delship );
DECLARE_DO_FUN(   do_deny     );
DECLARE_DO_FUN(   do_description );
DECLARE_DO_FUN( do_destro       );
DECLARE_DO_FUN( do_destroy      );
DECLARE_DO_FUN(   do_detrap   );
DECLARE_DO_FUN( do_devote  );
DECLARE_DO_FUN( do_dig     );
DECLARE_DO_FUN(   do_disarm   );
DECLARE_DO_FUN(   do_disconnect  );
DECLARE_DO_FUN( do_dismount   );
DECLARE_DO_FUN(   do_dmesg );
DECLARE_DO_FUN(   do_down     );
DECLARE_DO_FUN( do_drag    );
DECLARE_DO_FUN(   do_drink );
DECLARE_DO_FUN(   do_drop     );
DECLARE_DO_FUN(   do_diagnose );
DECLARE_DO_FUN(   do_east     );
DECLARE_DO_FUN(   do_eat      );
DECLARE_DO_FUN(   do_echo     );
DECLARE_DO_FUN(   do_emote );
DECLARE_DO_FUN(   do_empty );
DECLARE_DO_FUN(   do_enter );
DECLARE_DO_FUN(   do_equipment   );
DECLARE_DO_FUN(   do_examine  );
DECLARE_DO_FUN(   do_exits );
DECLARE_DO_FUN(   do_feed     );
DECLARE_DO_FUN(   do_fill     );
DECLARE_DO_FUN(   do_fixchar  );
DECLARE_DO_FUN(   do_flee     );
DECLARE_DO_FUN( do_foldarea   );
DECLARE_DO_FUN(   do_follow   );
DECLARE_DO_FUN( do_for          );
DECLARE_DO_FUN(   do_force );
DECLARE_DO_FUN( do_forceclose );
DECLARE_DO_FUN( do_fquit   );     /* Gorog */
DECLARE_DO_FUN( do_form_password);
DECLARE_DO_FUN(   do_freeze   );
DECLARE_DO_FUN(   do_get      );
DECLARE_DO_FUN(   do_give     );
DECLARE_DO_FUN(   do_glance   );
DECLARE_DO_FUN( do_gold         );
DECLARE_DO_FUN(   do_goto     );
DECLARE_DO_FUN( do_gouge   );
DECLARE_DO_FUN(   do_group );
DECLARE_DO_FUN(   do_grub  );
DECLARE_DO_FUN(   do_gtell );
DECLARE_DO_FUN( do_guilds       );
DECLARE_DO_FUN( do_guildtalk    );
DECLARE_DO_FUN( do_hedit   );
DECLARE_DO_FUN( do_hell    );
DECLARE_DO_FUN(   do_help     );
DECLARE_DO_FUN(   do_hide     );
DECLARE_DO_FUN( do_hitall  );
DECLARE_DO_FUN( do_hlist   );
DECLARE_DO_FUN(   do_holylight   );
DECLARE_DO_FUN(   do_homepage );
DECLARE_DO_FUN( do_hset    );
DECLARE_DO_FUN(   do_i107     );
DECLARE_DO_FUN(   do_ide      );
DECLARE_DO_FUN(   do_idea     );
DECLARE_DO_FUN(   do_immortalize );
DECLARE_DO_FUN(   do_immtalk  );
DECLARE_DO_FUN(   do_induct   );
DECLARE_DO_FUN( do_installarea   );
DECLARE_DO_FUN( do_instaroom  );
DECLARE_DO_FUN( do_instazone  );
DECLARE_DO_FUN(   do_inventory   );
DECLARE_DO_FUN(   do_invis );
DECLARE_DO_FUN(   do_kick     );
DECLARE_DO_FUN(   do_kill     );
DECLARE_DO_FUN( do_languages    );
DECLARE_DO_FUN( do_last    );
DECLARE_DO_FUN(   do_leave );
DECLARE_DO_FUN(   do_level );
DECLARE_DO_FUN(   do_light );
DECLARE_DO_FUN(   do_list     );
DECLARE_DO_FUN(   do_litterbug   );
DECLARE_DO_FUN( do_loadarea   );
DECLARE_DO_FUN( do_loadup  );
DECLARE_DO_FUN(   do_lock     );
DECLARE_DO_FUN(   do_log      );
DECLARE_DO_FUN(   do_look     );
DECLARE_DO_FUN(   do_low_purge   );
DECLARE_DO_FUN( do_mailroom   );
DECLARE_DO_FUN(   do_makeboard   );
DECLARE_DO_FUN(   do_makeclan );
DECLARE_DO_FUN( do_makeship     );
DECLARE_DO_FUN( do_makeguild    );
DECLARE_DO_FUN( do_makerepair );
DECLARE_DO_FUN( do_makeshop   );
DECLARE_DO_FUN( do_makewizlist   );
DECLARE_DO_FUN(   do_memory   );
DECLARE_DO_FUN( do_mcreate );
DECLARE_DO_FUN( do_mdelete );
DECLARE_DO_FUN(   do_mfind );
DECLARE_DO_FUN(   do_minvoke  );
DECLARE_DO_FUN( do_mlist   );
DECLARE_DO_FUN( do_mount   );
DECLARE_DO_FUN(   do_mset     );
DECLARE_DO_FUN(   do_mstat );
DECLARE_DO_FUN(   do_murde );
DECLARE_DO_FUN(   do_murder   );
DECLARE_DO_FUN(   do_music );
DECLARE_DO_FUN(   do_mwhere   );
DECLARE_DO_FUN( do_name    );
DECLARE_DO_FUN( do_newbiechat   );
DECLARE_DO_FUN( do_newbieset    );
DECLARE_DO_FUN( do_newzones   );
DECLARE_DO_FUN(	do_negotiate    );
DECLARE_DO_FUN(	do_nooc		);
DECLARE_DO_FUN(   do_noemote  );
DECLARE_DO_FUN( do_noresolve  );
DECLARE_DO_FUN(   do_north );
DECLARE_DO_FUN( do_northeast  );
DECLARE_DO_FUN( do_northwest  );
DECLARE_DO_FUN(   do_notell   );
DECLARE_DO_FUN( do_notitle      );
DECLARE_DO_FUN(   do_noteroom );
DECLARE_DO_FUN( do_ocreate );
DECLARE_DO_FUN( do_odelete );
DECLARE_DO_FUN(   do_ofind );
DECLARE_DO_FUN(   do_ogrub    );
DECLARE_DO_FUN(   do_oinvoke  );
DECLARE_DO_FUN(   do_oldscore );
DECLARE_DO_FUN( do_olist   );
DECLARE_DO_FUN(   do_open     );
DECLARE_DO_FUN( do_opentourney  );
DECLARE_DO_FUN(   do_order );
DECLARE_DO_FUN(   do_oset     );
DECLARE_DO_FUN(   do_ostat );
DECLARE_DO_FUN(   do_outcast  );
DECLARE_DO_FUN(   do_owhere   );
DECLARE_DO_FUN( do_pager   );
DECLARE_DO_FUN(   do_pardon   );
DECLARE_DO_FUN(   do_password );
DECLARE_DO_FUN(   do_peace );
DECLARE_DO_FUN(   do_pick     );
DECLARE_DO_FUN( do_poison_weapon);
DECLARE_DO_FUN(   do_practice );
DECLARE_DO_FUN( do_prompt  );
DECLARE_DO_FUN( do_pull    );
DECLARE_DO_FUN(   do_punch );
DECLARE_DO_FUN(   do_purge );
DECLARE_DO_FUN( do_push    );
DECLARE_DO_FUN(   do_put      );
DECLARE_DO_FUN( do_qpset   );
DECLARE_DO_FUN(   do_quaff );
DECLARE_DO_FUN(   do_quest );
DECLARE_DO_FUN(   do_qui      );
DECLARE_DO_FUN(   do_quit     );
DECLARE_DO_FUN(   do_rank          );
DECLARE_DO_FUN( do_rat     );
DECLARE_DO_FUN( do_rdelete );
DECLARE_DO_FUN( do_rebeep  );
DECLARE_DO_FUN(   do_reboo );
DECLARE_DO_FUN(   do_reboot   );
DECLARE_DO_FUN( do_recall  );
DECLARE_DO_FUN(   do_recho );
DECLARE_DO_FUN(   do_rdesc );
DECLARE_DO_FUN(   do_recite   );
DECLARE_DO_FUN(   do_redit );
DECLARE_DO_FUN( do_regoto       );
DECLARE_DO_FUN(   do_remove   );
DECLARE_DO_FUN(   do_rent     );
DECLARE_DO_FUN(   do_repair   );
DECLARE_DO_FUN(   do_repairset   );
DECLARE_DO_FUN(   do_repairshops );
DECLARE_DO_FUN(   do_repairstat  );
DECLARE_DO_FUN(   do_reply );
DECLARE_DO_FUN(   do_report   );
DECLARE_DO_FUN(   do_rescue   );
DECLARE_DO_FUN(   do_rest     );
DECLARE_DO_FUN( do_reset   );
DECLARE_DO_FUN( do_resetship  );
DECLARE_DO_FUN(   do_restore  );
DECLARE_DO_FUN(   do_restoretime );
DECLARE_DO_FUN(   do_restrict );
DECLARE_DO_FUN( do_retire       );
DECLARE_DO_FUN( do_retran       );
DECLARE_DO_FUN(   do_return   );
DECLARE_DO_FUN(   do_revert   );
DECLARE_DO_FUN( do_rlist   );
DECLARE_DO_FUN( do_rreset  );
DECLARE_DO_FUN(   do_rset     );
DECLARE_DO_FUN(   do_rstat );
DECLARE_DO_FUN(   do_sacrifice   );
DECLARE_DO_FUN(   do_save     );
DECLARE_DO_FUN( do_savearea   );
DECLARE_DO_FUN(   do_say      );
DECLARE_DO_FUN( do_scan         );
DECLARE_DO_FUN(   do_score );
DECLARE_DO_FUN( do_scribe       );
DECLARE_DO_FUN( do_search  );
DECLARE_DO_FUN(   do_sedit );
DECLARE_DO_FUN(   do_sell     );
DECLARE_DO_FUN( do_set_boot_time);
DECLARE_DO_FUN( do_setclan );
DECLARE_DO_FUN( do_setship      );
DECLARE_DO_FUN(   do_shops );
DECLARE_DO_FUN(   do_shopset  );
DECLARE_DO_FUN(   do_shopstat );
DECLARE_DO_FUN(   do_shout );
DECLARE_DO_FUN( do_shove   );
DECLARE_DO_FUN( do_showclan   );
DECLARE_DO_FUN( do_showship     );
DECLARE_DO_FUN(   do_shutdow  );
DECLARE_DO_FUN(   do_shutdown );
DECLARE_DO_FUN(   do_silence  );
DECLARE_DO_FUN(   do_sit      );
DECLARE_DO_FUN(   do_sla      );
DECLARE_DO_FUN(   do_slay     );
DECLARE_DO_FUN(   do_sleep );
DECLARE_DO_FUN( do_slice        );
DECLARE_DO_FUN( do_slist        );
DECLARE_DO_FUN(   do_slookup  );
DECLARE_DO_FUN(   do_smoke );
DECLARE_DO_FUN(   do_sneak );
DECLARE_DO_FUN(   do_snoop );
DECLARE_DO_FUN(   do_sober );
DECLARE_DO_FUN(   do_socials  );
DECLARE_DO_FUN(   do_south );
DECLARE_DO_FUN(   do_southeast   );
DECLARE_DO_FUN(   do_southwest   );
DECLARE_DO_FUN( do_speak        );
DECLARE_DO_FUN(   do_split );
DECLARE_DO_FUN(   do_sset     );
DECLARE_DO_FUN(   do_stand );
DECLARE_DO_FUN( do_starttourney );
DECLARE_DO_FUN(   do_steal );
DECLARE_DO_FUN(   do_sting );
DECLARE_DO_FUN(   do_stun     );
DECLARE_DO_FUN(   do_switch   );
DECLARE_DO_FUN(   do_tail     );
DECLARE_DO_FUN(   do_tamp     );
DECLARE_DO_FUN(   do_tell     );
DECLARE_DO_FUN(   do_time     );
DECLARE_DO_FUN(   do_timecmd  );
DECLARE_DO_FUN(   do_title );
DECLARE_DO_FUN( do_trace_comlink );
DECLARE_DO_FUN( do_track   );
DECLARE_DO_FUN(   do_transfer );
DECLARE_DO_FUN(   do_trust );
DECLARE_DO_FUN(   do_typo     );
DECLARE_DO_FUN(   do_unfoldarea  );
DECLARE_DO_FUN( do_unhell  );
DECLARE_DO_FUN(   do_unlock   );
DECLARE_DO_FUN( do_unsilence    );
DECLARE_DO_FUN(   do_up    );
DECLARE_DO_FUN(   do_users );
DECLARE_DO_FUN(   do_value );
DECLARE_DO_FUN(   do_visible  );
DECLARE_DO_FUN( do_vnums   );
DECLARE_DO_FUN( do_vsearch );
DECLARE_DO_FUN(   do_wake     );
DECLARE_DO_FUN(   do_wear     );
DECLARE_DO_FUN(   do_weather  );
DECLARE_DO_FUN(   do_west     );
DECLARE_DO_FUN(   do_where );
DECLARE_DO_FUN(   do_who      );
DECLARE_DO_FUN(   do_whois );
DECLARE_DO_FUN(   do_wimpy );
DECLARE_DO_FUN(   do_wizhelp  );
DECLARE_DO_FUN( do_wizlist );
DECLARE_DO_FUN(   do_wizlock  );
DECLARE_DO_FUN(   do_yell     );
DECLARE_DO_FUN(   do_zap      );
DECLARE_DO_FUN( do_zones   );

/* mob prog stuff */
DECLARE_DO_FUN( do_mp_close_passage );
DECLARE_DO_FUN( do_mp_damage );
DECLARE_DO_FUN( do_mp_restore );
DECLARE_DO_FUN( do_mp_refresh );
DECLARE_DO_FUN( do_mp_open_passage );
DECLARE_DO_FUN( do_mp_practice );
DECLARE_DO_FUN( do_mp_slay);
DECLARE_DO_FUN( do_mpadvance    );
DECLARE_DO_FUN( do_mpsound      );
DECLARE_DO_FUN( do_mpsetsound   );
DECLARE_DO_FUN( do_mpasound     );
DECLARE_DO_FUN( do_mpat         );
DECLARE_DO_FUN( do_mpdream );
DECLARE_DO_FUN( do_mp_deposit );
DECLARE_DO_FUN( do_mp_withdraw   );
DECLARE_DO_FUN( do_mpecho       );
DECLARE_DO_FUN( do_mpechoaround );
DECLARE_DO_FUN( do_mpechoat     );
DECLARE_DO_FUN( do_mpedit       );
DECLARE_DO_FUN( do_mrange       );
DECLARE_DO_FUN( do_opedit       );
DECLARE_DO_FUN( do_orange       );
DECLARE_DO_FUN( do_rpedit       );
DECLARE_DO_FUN( do_mpforce      );
DECLARE_DO_FUN( do_mpinvis );
DECLARE_DO_FUN( do_mpgoto       );
DECLARE_DO_FUN( do_mpjunk       );
DECLARE_DO_FUN( do_mpkill       );
DECLARE_DO_FUN( do_mpmload      );
DECLARE_DO_FUN( do_mpmset  );
DECLARE_DO_FUN( do_mpnothing  );
DECLARE_DO_FUN( do_mpoload      );
DECLARE_DO_FUN( do_mposet  );
DECLARE_DO_FUN( do_mppurge      );
DECLARE_DO_FUN( do_mpstat       );
DECLARE_DO_FUN( do_opstat       );
DECLARE_DO_FUN( do_rpstat       );
DECLARE_DO_FUN( do_mptransfer   );
DECLARE_DO_FUN( do_mpapply );
DECLARE_DO_FUN( do_mpapplyb   );
DECLARE_DO_FUN( do_mppkset );
DECLARE_DO_FUN( do_mpgain  );
DECLARE_DO_FUN( do_mp_alignshift );
DECLARE_DO_FUN( do_mp_inject );
/*
 * Spell functions.
 * Defined in magic.c.
 */
DECLARE_SPELL_FUN(   spell_null     );
DECLARE_SPELL_FUN(   spell_notfound    );
DECLARE_SPELL_FUN(   spell_acid_blast  );
DECLARE_SPELL_FUN(   spell_blindness      );
DECLARE_SPELL_FUN(   spell_change_sex  );
DECLARE_SPELL_FUN(   spell_charm_person   );
DECLARE_SPELL_FUN(   spell_control_weather   );
DECLARE_SPELL_FUN(   spell_create_food );
DECLARE_SPELL_FUN(   spell_create_water   );
DECLARE_SPELL_FUN(   spell_cure_blindness );
DECLARE_SPELL_FUN(   spell_cure_poison );
DECLARE_SPELL_FUN(   spell_detect_poison  );
DECLARE_SPELL_FUN(   spell_dispel_evil );
DECLARE_SPELL_FUN(   spell_dispel_magic   );
DECLARE_SPELL_FUN(      spell_dream             );
DECLARE_SPELL_FUN(   spell_earthquake  );
DECLARE_SPELL_FUN(   spell_energy_drain   );
DECLARE_SPELL_FUN(   spell_farsight    );
DECLARE_SPELL_FUN(   spell_fireball    );
DECLARE_SPELL_FUN(   spell_identify    );
DECLARE_SPELL_FUN(   spell_invis    );
DECLARE_SPELL_FUN(   spell_know_alignment );
DECLARE_SPELL_FUN(   spell_lightning_bolt );
DECLARE_SPELL_FUN(   spell_poison      );
DECLARE_SPELL_FUN(   spell_remove_invis   );
DECLARE_SPELL_FUN(   spell_remove_trap );
DECLARE_SPELL_FUN(   spell_sleep    );
DECLARE_SPELL_FUN(   spell_smaug    );
DECLARE_SPELL_FUN(   spell_ventriloquate  );
DECLARE_SPELL_FUN(   spell_weaken      );
DECLARE_SPELL_FUN(   spell_acid_breath );
DECLARE_SPELL_FUN(   spell_fire_breath );
DECLARE_SPELL_FUN(   spell_frost_breath   );
DECLARE_SPELL_FUN(   spell_gas_breath  );
DECLARE_SPELL_FUN(   spell_lightning_breath  );

DECLARE_SPELL_FUN(      spell_hand_of_chaos                 );
DECLARE_SPELL_FUN(      spell_black_lightning               );
DECLARE_SPELL_FUN(      spell_full_automatic                );

/*
 * OS-dependent declarations.
 * These are all very standard library functions,
 *   but some systems have incomplete or non-ansi header files.
 */
#if   defined(_AIX)
char *   crypt    args( ( const char *key, const char *salt ) );
#endif

#if   defined(apollo)
int   atoi     args( ( const char *string ) );
void *   calloc      args( ( unsigned nelem, size_t size ) );
char *   crypt    args( ( const char *key, const char *salt ) );
#endif

#if   defined(hpux)
char *   crypt    args( ( const char *key, const char *salt ) );
#endif

#if   defined(interactive)
#endif

#if   defined(linux)
char *   crypt    args( ( const char *key, const char *salt ) );
#endif

#if   defined(MIPS_OS)
char *   crypt    args( ( const char *key, const char *salt ) );
#endif

#if   defined(NeXT)
char *   crypt    args( ( const char *key, const char *salt ) );
#endif

#if   defined(sequent)
char *   crypt    args( ( const char *key, const char *salt ) );
int   fclose      args( ( FILE *stream ) );
int   fprintf     args( ( FILE *stream, const char *format, ... ) );
int   fread    args( ( void *ptr, int size, int n, FILE *stream ) );
int   fseek    args( ( FILE *stream, long offset, int ptrname ) );
void  perror      args( ( const char *s ) );
int   ungetc      args( ( int c, FILE *stream ) );
#endif

#if   defined(sun)
char *   crypt    args( ( const char *key, const char *salt ) );
int   fclose      args( ( FILE *stream ) );
int   fprintf     args( ( FILE *stream, const char *format, ... ) );
/*
#if   defined(SYSV)
*/
size_t   fread    args( ( void *ptr, size_t size, size_t n,
/*          FILE *stream ) );
#else
int   fread    args( ( void *ptr, int size, int n, FILE *stream ) );
#endif
*/
int   fseek    args( ( FILE *stream, long offset, int ptrname ) );
void  perror      args( ( const char *s ) );
int   ungetc      args( ( int c, FILE *stream ) );
#endif

#if   defined(ultrix)
char *   crypt    args( ( const char *key, const char *salt ) );
#endif

/*
 * The crypt(3) function is not available on some operating systems.
 * In particular, the U.S. Government prohibits its export from the
 *   United States to foreign countries.
 * Turn on NOCRYPT to keep passwords in plain text.
 */
#if   defined(NOCRYPT)
#define crypt(s1, s2)   (s1)
#endif


/*
 * Data files used by the server.
 *
 * AREA_LIST contains a list of areas to boot.
 * All files are read in completely at bootup.
 * Most output files (bug, idea, typo, shutdown) are append-only.
 *
 * The NULL_FILE is held open so that we have a stream handle in reserve,
 *   so players can go ahead and telnet to all the other descriptors.
 * Then we close it whenever we need to open a file (e.g. a save file).
 */
#define ACCOUNT_DIR  "../account/"  /* Account files */
#define HOME_DIR     "../home/"     /* Player Homes */
#define PLAYER_DIR   "../player/"   /* Player files         */
#define BACKUP_DIR   "../backup/"    /* Backup Player files    */
#define GOD_DIR      "../gods/"  /* God Info Dir         */
#define BOARD_DIR    "../boards/"   /* Board data dir    */
#define CLAN_DIR     "../clans/" /* Clan data dir     */
#define SHIP_DIR     "../space/"
#define SPACE_DIR    "../space/"    
#define PLANET_DIR   "../planets/"    
#define GUARD_DIR    "../planets/"    
#define GUILD_DIR    "../guilds/"    /* Guild data dir               */
#define BUILD_DIR    "../building/"  /* Online building save dir     */
#define SYSTEM_DIR   "../system/"   /* Main system files    */
#define PROG_DIR     "mudprogs/" /* MUDProg files     */
#define CORPSE_DIR   "../corpses/"  /* Corpses        */
#define NULL_FILE    "/dev/null" /* To reserve one stream   */
#define HTML_DIR     "~/public_html/" /* web directory */
#define WEBHELP_DIR  HTML_DIR "helps/" /* Webhelp directory */
#define AREA_LIST    "area.lst"  /* List of areas     */
#define BAN_LIST     "ban.lst"       /* List of bans                 */
#define CLAN_LIST    "clan.lst"  /* List of clans     */
#define SHIP_LIST    "ship.lst"
#define PLANET_LIST  "planet.lst"
#define SPACE_LIST   "space.lst"
#define BOUNTY_LIST  "bounty.lst"      
#define DISINTIGRATION_LIST   "disintigration.lst"
#define SENATE_LIST  "senate.lst"   /* List of senators     */
#define GUILD_LIST   "guild.lst"     /* List of guilds               */
#define GOD_LIST     "gods.lst"  /* List of gods         */
#define GUARD_LIST   "guard.lst"

#define BOARD_FILE   "boards.txt"      /* For bulletin boards   */
#define SHUTDOWN_FILE   "shutdown.txt"    /* For 'shutdown'  */
#define POLICY_FILE   SYSTEM_DIR "policy.txt"

/* what the heck??? - Parnic
#define COPYOVER_FILE SYSTEM_DIR "~/databat/swr/dist/src/system/copyover.dat" * for warm reboots    *
#define EXE_FILE      "/home/databat/swr/dist/src/swreality"            * executable path     *
*/
#define COPYOVER_FILE SYSTEM_DIR "copyover.dat" 	/* for warm reboots    */
#define EXE_FILE      "../src/swreality"            	/* executable path */

#define RIPSCREEN_FILE  SYSTEM_DIR "mudrip.rip"
#define RIPTITLE_FILE   SYSTEM_DIR "mudtitle.rip"
#define ANSITITLE_FILE  SYSTEM_DIR "mudtitle.ans"
#define ASCTITLE_FILE   SYSTEM_DIR "mudtitle.asc"
#define BOOTLOG_FILE SYSTEM_DIR "boot.txt"     /* Boot up error file  */
#define BUG_FILE  SYSTEM_DIR "bugs.txt"     /* For 'bug' and bug( )*/
#define IDEA_FILE SYSTEM_DIR "ideas.txt"    /* For 'idea'       */
#define TYPO_FILE SYSTEM_DIR "typos.txt"    /* For 'typo'       */
#define LOG_FILE  SYSTEM_DIR "log.txt"   /* For talking in logged rooms */
#define WIZLIST_FILE SYSTEM_DIR "WIZLIST"   /* Wizlist       */
#define WEBWHO_FILE  SYSTEM_DIR "online.html"    /* Source html file for the webwho */
#define WEBHELP_FILE SYSTEM_DIR "help.html"      /* Source html file for the webhelp generator */
#define REQUEST_PIPE SYSTEM_DIR "REQUESTS"     /* Request FIFO  */
#define SKILL_FILE   SYSTEM_DIR "skills.dat"   /* Skill table   */
#define HERB_FILE SYSTEM_DIR "herbs.dat"    /* Herb table       */
#define EXPLOSIVE_FILE SYSTEM_DIR "explosives.dat" /* Explosive table */
#define MEDICINE_FILE SYSTEM_DIR "medicine.dat"    /* Medicine table */
#define SOCIAL_FILE  SYSTEM_DIR "socials.dat"  /* Socials       */
#define COMMAND_FILE SYSTEM_DIR "commands.dat" /* Commands      */
#define USAGE_FILE   SYSTEM_DIR "usage.txt"    /* How many people are on 
                       every half hour - trying to
                       determine best reboot time */

/*
 * Our function prototypes.
 * One big lump ... this is every function in Merc.
 */
#define CD  CHAR_DATA
#define MID MOB_INDEX_DATA
#define OD  OBJ_DATA
#define OID OBJ_INDEX_DATA
#define RID ROOM_INDEX_DATA
#define SF  SPEC_FUN
#define BD  BOARD_DATA
#define CL  CLAN_DATA
#define EDD EXTRA_DESCR_DATA
#define RD  RESET_DATA
#define ED  EXIT_DATA
#define  ST SOCIALTYPE
#define  CO COUNCIL_DATA
#define DE  DEITY_DATA
#define SK  SKILLTYPE
#define SH      SHIP_DATA

/* act_comm.c */
void    sound_to_room( ROOM_INDEX_DATA *room , char *argument );
bool  circle_follow  args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
void  add_follower   args( ( CHAR_DATA *ch, CHAR_DATA *master ) );
void  stop_follower  args( ( CHAR_DATA *ch ) );
void  die_follower   args( ( CHAR_DATA *ch ) );
bool  is_same_group  args( ( CHAR_DATA *ach, CHAR_DATA *bch ) );
void  send_rip_screen args( ( CHAR_DATA *ch ) );
void  send_rip_title args( ( CHAR_DATA *ch ) );
void  send_ansi_title args( ( CHAR_DATA *ch ) );
void  send_ascii_title args( ( CHAR_DATA *ch ) );
void  to_channel  args( ( const char *argument, int channel,
            const char *verb, sh_int level ) );
void     talk_auction    args( ( char *argument ) );
bool    knows_language  args( ( CHAR_DATA *ch, int language,
            CHAR_DATA *cch ) );
bool    can_learn_lang  args( ( CHAR_DATA *ch, int language ) );
int     countlangs      args( ( int languages ) );
char *  translate       args( ( CHAR_DATA *ch, CHAR_DATA *victim,
            const char *argument ) );
char *   obj_short   args( ( OBJ_DATA *obj ) );
void    trace           args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
char *  com_freq     args( ( OBJ_DATA *comlink ) );
int     find_lang    args( ( int lang ) );

/* act_info.c */
CHAR_DATA *get_char_world_pc args(( CHAR_DATA *ch, char *argument ) );
int   get_door args( ( char *arg ) );
char *   format_obj_to_char   args( ( OBJ_DATA *obj, CHAR_DATA *ch,
                bool fShort ) );
void  show_list_to_char args( ( OBJ_DATA *list, CHAR_DATA *ch,
                bool fShort, bool fShowNothing ) );
void look_sky args(( CHAR_DATA *ch ));
/* StarMap was written by Nebseni of Clandestine MUD and ported to Smaug
by Desden, el Chaman Tibetano. Ported to SWR by Arcturus */

/* act_move.c */
void  clear_vrooms   args( ( void ) );
ED *  find_door   args( ( CHAR_DATA *ch, char *arg, bool quiet ) );
ED *  get_exit args( ( ROOM_INDEX_DATA *room, sh_int dir ) );
ED *  get_exit_to args( ( ROOM_INDEX_DATA *room, sh_int dir, int vnum ) );
ED *  get_exit_num   args( ( ROOM_INDEX_DATA *room, sh_int count ) );
ch_ret   move_char   args( ( CHAR_DATA *ch, EXIT_DATA *pexit, int fall ) );
void  teleport args( ( CHAR_DATA *ch, sh_int room, int flags ) );
sh_int   encumbrance args( ( CHAR_DATA *ch, sh_int move ) );
bool  will_fall   args( ( CHAR_DATA *ch, int fall ) );
int     wherehome       args( ( CHAR_DATA *ch ) );
void toggle_bexit_flag       args( ( EXIT_DATA *pexit, int flag ) );
void set_bexit_flag          args( ( EXIT_DATA *pexit, int flag ) );
void remove_bexit_flag       args( ( EXIT_DATA *pexit, int flag ) );
extern char *  const   day_name[];
extern char *  const   month_name[];

/* act_obj.c */
obj_ret  damage_obj  args( ( OBJ_DATA *obj ) );
sh_int   get_obj_resistance args( ( OBJ_DATA *obj ) );
void    save_clan_storeroom args( ( CHAR_DATA *ch, CLAN_DATA *clan ) );
void    obj_fall     args( ( OBJ_DATA *obj, bool through ) );

/* act_wiz.c */
void              close_area    args( ( AREA_DATA *pArea ) );
RID * find_location  args( ( CHAR_DATA *ch, char *arg ) );
void    echo_to_room    args( ( sh_int AT_COLOR, ROOM_INDEX_DATA *room, char *argument ) );
void  echo_to_all args( ( sh_int AT_COLOR, char *argument,
            sh_int tar ) );
void     get_reboot_string args( ( void ) );
struct tm *update_time  args( ( struct tm *old_time ) );
void  free_social args( ( SOCIALTYPE *social ) );
void  add_social  args( ( SOCIALTYPE *social ) );
void  free_command   args( ( CMDTYPE *command ) );
void  unlink_command args( ( CMDTYPE *command ) );
void  add_command args( ( CMDTYPE *command ) );

/* boards.c */
void  load_boards args( ( void ) );
BD *  get_board   args( ( OBJ_DATA *obj ) );
void  free_note   args( ( NOTE_DATA *pnote ) );

/* build.c */
char *   flag_string        args( ( int bitvector, char * const flagarray[] ) );
int      get_dir            args( ( char *txt  ) );
char *   strip_cr           args( ( char *str  ) );
int      get_oflag          args( ( char *flag ) );
int      get_mpflag         args( ( char *flag ) );
int      get_rflag          args( ( char *flag ) );
int      get_exflag         args( ( char *flag ) );
int      get_wearloc        args( ( char *flag ) );
int      get_atype          args( ( char *flag ) );
sh_int   get_weapontype     args( ( char *flag ) );
int      get_damtype        args( ( char *flag ) );
int      get_weapon_flag    args( ( char *flag ) );
int      get_component_flag args( ( char *flag ) );
int      get_fflag          args( ( char *flag ) );
int      get_traptype       args( ( char *flag ) );
int      get_trapflag       args( ( char *flag ) );
int      get_aflag          args( ( char *flag ) );
int      get_otype          args( ( char *flag ) );
int      get_wanted_flag    args( ( char *flag ) );
int      get_vip_flag       args( ( char *flag ) );
int      get_wflag          args( ( char *flag ) );
int      get_pcflag         args( ( char *flag ) );
int      get_raceflag       args( ( char *flag ) );
int      get_trigflag       args( ( char *flag ) );
int      get_partflag       args( ( char *flag ) );
int      get_risflag        args( ( char *flag ) );
int      get_plrflag        args( ( char *flag ) );
int      get_attackflag     args( ( char *flag ) );
int      get_defenseflag    args( ( char *flag ) );
int      get_langflag       args( ( char *flag ) );
int      get_rankflag       args( ( char *flag ) );
char *   const key_types[LOCK_MAX];

/* combat.c */
int      get_weapon_family  args( ( OBJ_DATA *obj ) );
int      throwing_mastery_skill args( ( int weapontype ) );
bool     is_melee_weapon    args( ( int weapontype ) );
bool     parryable_weapon   args( ( OBJ_DATA *weapon ) );
void     improve_reflexes   args( ( CHAR_DATA *ch, bool success ) );
int      check_reflexes     args( ( CHAR_DATA *ch ) );

/* clans.c */
CL *  get_clan    args( ( char *name ) );
void  load_clans     args( ( void ) );
void  save_clan      args( ( CLAN_DATA *clan ) );
void  save_all_clans args( ( void ) );
void  load_senate    args( ( void ) );
void  save_senate    args( ( void ) );
void  load_ranks     args( ( void ) );
void  save_ranks     args( ( CLAN_DATA *clan ) );
void  save_all_ranks args( ( void ) );
PLANET_DATA *  get_planet  args( ( char *name ) );
void  load_planets      args( ( void ) );
void  save_planet    args( ( PLANET_DATA *planet ) );
void  load_politics  args( ( void ) );
long    get_taxes               args( ( PLANET_DATA *planet ) );

/* Stuff by Arcturus */
bool    isally                  args( (CLAN_DATA *clan, CLAN_DATA *opclan) );
bool    isenemy                 args( (CLAN_DATA *clan, CLAN_DATA *opclan) );
PLANET_DATA * planet_from_vnum  args( ( int vnum ) );
sh_int  rank_slot_to_sn         args( ( CLAN_DATA *clan, sh_int slot ) );
sh_int  get_top_authority_sn    args( ( CLAN_DATA *clan ) );
bool    ch_has_authority        args( ( CHAR_DATA *ch, CHAR_DATA *vict ) );
sh_int  get_low_authority_sn    args( ( CLAN_DATA *clan ) );
sh_int  get_next_rank_sn        args( ( CLAN_DATA *clan, sh_int slot ) );
sh_int  get_prev_rank_sn        args( ( CLAN_DATA *clan, sh_int slot ) );
bool    clan_perform_action     args( ( CHAR_DATA *ch, int action ) );
bool    can_promote_to_sn       args( ( CHAR_DATA *ch, int new_sn ) );
void    sort_ranks              args( ( CLAN_DATA *clan ) );
int     get_wages_by_slot       args( ( CLAN_DATA *clan, sh_int slot ) );
void    fix_authority_loss      args( ( CLAN_DATA *clan ) );
void    adjust_authority_sn     args( ( CLAN_DATA *clan, int sn ) );
void    load_roster             args( ( ) );
void    save_roster             args( ( CLAN_DATA *clan ) );
void    fread_roster            args( ( ROSTER_DATA *roster, FILE *fp ) );
void    update_roster           args( ( CHAR_DATA *ch, int action ) );
ROSTER_DATA *get_roster         args( ( CHAR_DATA *ch ) );
void    initialize_roster       args( ( CLAN_DATA *clan ) );

/* engineering.c */
void    abort_creation          args( ( COMPONENT_LIST *component_list, CHAR_DATA *ch) );

/* bounty.c */
BOUNTY_DATA  * get_disintigration   args( ( char *target ) );
void        load_bounties   args( ( void ) );
void        save_bounties   args( ( void ) );
void        save_disintigrations   args( ( void ) );
void        remove_disintigration   args( ( BOUNTY_DATA *bounty ) );
void      claim_disintigration    args( ( CHAR_DATA *ch , CHAR_DATA *victim ) );
bool        is_disintigration args( ( CHAR_DATA *victim ) );

/* space.c */
SH        *  get_ship                args( ( char *name ) );
void         load_ships              args( ( void ) );
void         save_ship            args( ( SHIP_DATA *ship ) );
void         load_space             args( ( void ) );
void         save_starsystem        args( ( SPACE_DATA *starsystem ) );
SPACE_DATA * starsystem_from_name   args( ( char *name ) );
SPACE_DATA * starsystem_from_vnum   args( ( int vnum ) );
SHIP_DATA  * ship_from_obj          args( ( int vnum ) );
SHIP_DATA  * ship_from_entrance     args( ( int vnum ) );
SHIP_DATA  * ship_from_hanger       args( ( int vnum ) );
SHIP_DATA  * ship_from_dock       args( ( int vnum ) );
SHIP_DATA  * ship_from_vnum         args( ( int vnum ) );
SHIP_DATA  * ship_from_cockpit      args( ( int vnum ) );
SHIP_DATA  * ship_from_navseat      args( ( int vnum ) );
SHIP_DATA  * ship_from_coseat       args( ( int vnum ) );
SHIP_DATA  * ship_from_pilotseat    args( ( int vnum ) );
SHIP_DATA  * ship_from_gunseat      args( ( int vnum ) );
SHIP_DATA  * ship_from_turret       args( ( int vnum ) );
SHIP_DATA  * ship_from_engine       args( ( int vnum ) );
SHIP_DATA  * ship_from_pilot        args( ( char *name ) );
SHIP_DATA  * get_ship_here          args( ( char *name , SPACE_DATA *starsystem ) );
void         showstarsystem         args( ( CHAR_DATA *ch , SPACE_DATA *starsystem ) );
void         update_space           args( ( void ) );
void         recharge_ships         args( ( void ) );
void         move_ships             args( ( void ) );
void         update_bus             args( ( void ) );
void         update_traffic         args( ( void ) );
bool         check_pilot            args( ( CHAR_DATA *ch , SHIP_DATA *ship ) );
bool         is_rental              args( ( CHAR_DATA *ch , SHIP_DATA *ship ) );
void         echo_to_ship           args( ( int color , SHIP_DATA *ship , char *argument ) );
void         echo_to_cockpit        args( ( int color , SHIP_DATA *ship , char *argument ) );
void         echo_to_system         args( ( int color , SHIP_DATA *ship , char *argument , SHIP_DATA *ignore ) );
bool         extract_ship           args( ( SHIP_DATA *ship ) );
bool         ship_to_room           args( ( SHIP_DATA *ship , int vnum ) );
long         get_ship_value         args( ( SHIP_DATA *ship ) );
bool         rent_ship              args( ( CHAR_DATA *ch , SHIP_DATA *ship ) );
void         damage_ship            args( ( SHIP_DATA *ship , int min , int max, SHIP_DATA *attacker ) );
void         damage_ship_ch         args( ( SHIP_DATA *ship , int min , int max , CHAR_DATA *ch, SHIP_DATA *attacker ) );
void         destroy_ship           args( ( SHIP_DATA *ship , CHAR_DATA *ch ) );
void         ship_to_starsystem     args( ( SHIP_DATA *ship , SPACE_DATA *starsystem ) );
void         ship_from_starsystem   args( ( SHIP_DATA *ship , SPACE_DATA *starsystem ) );
void         new_missile            args( ( SHIP_DATA *ship , SHIP_DATA *target , CHAR_DATA *ch , int missiletype ) );
void         extract_missile        args( ( MISSILE_DATA *missile ) );
void         selfdestruct           args( ( CHAR_DATA *ch, char *argument) );
SHIP_DATA * ship_in_room            args( ( ROOM_INDEX_DATA *room, char *name ) );
void         load_cargo              args( ( void ) );
void         save_cargo              args( ( void ) );
void         fread_cargo             args( ( FILE *fp ) );
CARGO_DATA   *get_cargo              args( ( char *name ) );
int          get_cargo_num           args( ( char *name ) );
char         *get_cargo_name         args( ( int sn ) );

/* comm.c */
void  close_socket   args( ( DESCRIPTOR_DATA *dclose, bool force ) );
void  write_to_buffer   args( ( DESCRIPTOR_DATA *d, const char *txt,
            int length ) );
void  write_to_pager args( ( DESCRIPTOR_DATA *d, const char *txt,
            int length ) );
void  send_to_char   args( ( const char *txt, CHAR_DATA *ch ) );
void  send_to_char_color   args( ( const char *txt, CHAR_DATA *ch ) );
void  send_to_pager  args( ( const char *txt, CHAR_DATA *ch ) );
void  send_to_pager_color  args( ( const char *txt, CHAR_DATA *ch ) );
void  set_char_color  args( ( sh_int AType, CHAR_DATA *ch ) );
void  set_pager_color   args( ( sh_int AType, CHAR_DATA *ch ) );
void  ch_printf   args( ( CHAR_DATA *ch, char *fmt, ... ) );
void  pager_printf   args( (CHAR_DATA *ch, char *fmt, ...) );
void  log_printf  args( (char *fmt, ...) );
void  act      args( ( sh_int AType, const char *format, CHAR_DATA *ch,
             const void *arg1, const void *arg2, int type ) );
void  copyover_recover  args( (void) );
void  update_account_config args( ( CHAR_DATA *ch ) );
void  update_player_config args( ( DESCRIPTOR_DATA *d ) );

/* reset.c */
RD  * make_reset  args( ( char letter, int extra, int arg1, int arg2, int arg3 ) );
RD  * add_reset   args( ( AREA_DATA *tarea, char letter, int extra, int arg1, int arg2, int arg3 ) );
RD  * place_reset args( ( AREA_DATA *tarea, char letter, int extra, int arg1, int arg2, int arg3 ) );
void  reset_area  args( ( AREA_DATA * pArea ) );

/* random.c */
int   number_range   args( ( int from, int to ) );
int   number_percent args( ( void ) );

/* db.c */
extern WIZENT *        first_wiz;
extern WIZENT *        last_wiz;
WIZENT *get_wizent     args( ( CHAR_DATA *ch ) );
void add_to_wizlist    args( ( char *name, int level, char *title) );
void  show_file   args( ( CHAR_DATA *ch, char *filename ) );
char *   str_dup     args( ( char const *str ) );
void  boot_db     args( ( bool fCopyOver ) );
void  area_update args( ( void ) );
void  add_char args( ( CHAR_DATA *ch ) );
CD *  create_mobile  args( ( MOB_INDEX_DATA *pMobIndex ) );
OD *  create_object  args( ( OBJ_INDEX_DATA *pObjIndex, int level ) );
void  clear_char  args( ( CHAR_DATA *ch ) );
void  free_char   args( ( CHAR_DATA *ch ) );
char *   get_extra_descr   args( ( const char *name, EXTRA_DESCR_DATA *ed ) );
char *   get_extra_descr_obj  args( ( const char *name, EXTRA_DESCR_DATA *ed ) );
MID * get_mob_index  args( ( int vnum ) );
OID * get_obj_index  args( ( int vnum ) );
RID * get_room_index args( ( int vnum ) );
char  fread_letter   args( ( FILE *fp ) );
int   fread_number   args( ( FILE *fp ) );
char *   fread_string   args( ( FILE *fp ) );
char *   fread_string_nohash args( ( FILE *fp ) );
void  fread_to_eol   args( ( FILE *fp ) );
char *   fread_word  args( ( FILE *fp ) );
char *   fread_line  args( ( FILE *fp ) );
int   number_fuzzy   args( ( int number ) );
int   number_door args( ( void ) );
int   number_bits args( ( int width ) );
int   number_mm   args( ( void ) );
int   dice     args( ( int number, int size ) );
int   interpolate args( ( int level, int value_00, int value_32 ) );
void  smash_tilde args( ( char *str ) );
void  hide_tilde  args( ( char *str ) );
char *   show_tilde  args( ( char *str ) );
char *   stripclr    args( ( char *text ) );
char *   stripbgclr  args( ( char * text ) );
bool  str_cmp     args( ( const char *astr, const char *bstr ) );
bool  str_prefix  args( ( const char *astr, const char *bstr ) );
bool  str_infix   args( ( const char *astr, const char *bstr ) );
bool  str_suffix  args( ( const char *astr, const char *bstr ) );
char *   capitalize  args( ( const char *str ) );
char *   strlower args( ( const char *str ) );
char *   strupper args( ( const char *str ) );
char *  aoran     args( ( const char *str ) );
void  append_file args( ( CHAR_DATA *ch, char *file, char *str ) );
void  append_to_file args( ( char *file, char *str ) );
void  bug      args( ( const char *str, ... ) );
void  log_string_plus   args( ( const char *str, sh_int log_type, sh_int level ) );
RID * make_room   args( ( int vnum ) );
OID * make_object args( ( int vnum, int cvnum, char *name ) );
MID * make_mobile args( ( int vnum, int cvnum, char *name ) );
ED  * make_exit   args( ( ROOM_INDEX_DATA *pRoomIndex, ROOM_INDEX_DATA *to_room, sh_int door ) );
void  add_help args( ( HELP_DATA *pHelp ) );
void  fix_area_exits args( ( AREA_DATA *tarea ) );
void  load_area_file args( ( AREA_DATA *tarea, char *filename ) );
void  randomize_exits   args( ( ROOM_INDEX_DATA *room, sh_int maxdir ) );
void  make_wizlist   args( ( void ) );
void  tail_chain  args( ( void ) );
bool    delete_room     args( ( ROOM_INDEX_DATA *room ) );
bool    delete_obj      args( ( OBJ_INDEX_DATA *obj ) );
bool    delete_mob      args( ( MOB_INDEX_DATA *mob ) );
/* Functions to add to sorting lists. -- Altrag */
/*void   mob_sort args( ( MOB_INDEX_DATA *pMob ) );
void  obj_sort args( ( OBJ_INDEX_DATA *pObj ) );
void  room_sort   args( ( ROOM_INDEX_DATA *pRoom ) );*/
void  sort_area   args( ( AREA_DATA *pArea, bool proto ) );

/* build.c */
void  start_editing  args( ( CHAR_DATA *ch, char *data ) );
void  stop_editing   args( ( CHAR_DATA *ch ) );
void  edit_buffer args( ( CHAR_DATA *ch, char *argument ) );
char *   copy_buffer args( ( CHAR_DATA *ch ) );
bool  can_rmodify args( ( CHAR_DATA *ch, ROOM_INDEX_DATA *room ) );
bool  can_omodify args( ( CHAR_DATA *ch, OBJ_DATA *obj  ) );
bool  can_mmodify args( ( CHAR_DATA *ch, CHAR_DATA *mob ) );
bool  can_medit   args( ( CHAR_DATA *ch, MOB_INDEX_DATA *mob ) );
void  free_reset  args( ( AREA_DATA *are, RESET_DATA *res ) );
void  free_area   args( ( AREA_DATA *are ) );
void  assign_area args( ( CHAR_DATA *ch ) );
EDD * SetRExtra   args( ( ROOM_INDEX_DATA *room, char *keywords ) );
bool  DelRExtra   args( ( ROOM_INDEX_DATA *room, char *keywords ) );
EDD * SetOExtra   args( ( OBJ_DATA *obj, char *keywords ) );
bool  DelOExtra   args( ( OBJ_DATA *obj, char *keywords ) );
EDD * SetOExtraProto args( ( OBJ_INDEX_DATA *obj, char *keywords ) );
bool  DelOExtraProto args( ( OBJ_INDEX_DATA *obj, char *keywords ) );
void  fold_area   args( ( AREA_DATA *tarea, char *filename, bool install ) );
int   get_otype   args( ( char *type ) );
int   get_atype   args( ( char *type ) );
int   get_aflag   args( ( char *flag ) );
int   get_oflag   args( ( char *flag ) );
int   get_wflag   args( ( char *flag ) );
void  init_area_weather args( ( void ) ); /* From SMAUG, installed by Arcturus */
void  save_weatherdata  args( ( void ) ); /* From SMAUG, installed by Arcturus */

/* const.c */
extern   char *  const              political_states[POL_MAX];
extern   char *  const              rank_flags [];

/* fight.c */
int   max_fight   args( ( CHAR_DATA *ch ) );
void  violence_update   args( ( void ) );
ch_ret   multi_hit   args( ( CHAR_DATA *ch, CHAR_DATA *victim, int dt ) );
int      ris_damage  args( ( CHAR_DATA *ch, sh_int dam, int ris ) );
ch_ret   damage      args( ( CHAR_DATA *ch, CHAR_DATA *victim, int dam,
             int dt ) );
void  update_pos  args( ( CHAR_DATA *victim ) );
void  set_fighting   args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
void  stop_fighting  args( ( CHAR_DATA *ch, bool fBoth ) );
void  free_fight  args( ( CHAR_DATA *ch ) );
CD *  who_fighting   args( ( CHAR_DATA *ch ) );
void  check_killer   args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
void  check_attacker args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
void  death_cry   args( ( CHAR_DATA *ch ) );
void  stop_hunting   args( ( CHAR_DATA *ch ) );
void  stop_hating args( ( CHAR_DATA *ch ) );
void  stop_fearing   args( ( CHAR_DATA *ch ) );
void  start_hunting  args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
void  start_hating   args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
void  start_fearing  args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
bool  is_hunting  args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
bool  is_hating   args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
bool  is_fearing  args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
bool  is_safe     args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
bool  is_safe_nm  args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
bool  legal_loot  args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
bool    check_illegal_pk args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
void    raw_kill        args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );   
bool  in_arena args( ( CHAR_DATA *ch ) );

/* makeobjs.c */
void  make_corpse args( ( CHAR_DATA *ch, CHAR_DATA *killer ) );
void  make_blood  args( ( CHAR_DATA *ch ) );
void  make_bloodstain args( ( CHAR_DATA *ch ) );
void  make_scraps args( ( OBJ_DATA *obj ) );
void  make_fire   args( ( ROOM_INDEX_DATA *in_room, sh_int timer) );
void  make_puddle args( ( OBJ_DATA *obj ) );
OD *  make_trap   args( ( int v0, int v1, int v2, int v3 ) );
OD *  create_money   args( ( int amount ) );

/* misc.c */
void actiondesc args( ( CHAR_DATA *ch, OBJ_DATA *obj, void *vo ) );
void jedi_checks  args( ( CHAR_DATA *ch ) );
void jedi_bonus   args( ( CHAR_DATA *ch ) );
void sith_penalty args( ( CHAR_DATA *ch ) );
char *  num_punct        args( (  int foo ) );
void loginmsg     args( ( CHAR_DATA *ch ) );
void quitmsg      args( ( CHAR_DATA *ch ) );
void load_races   args( ( void ) );
void save_races   args( ( void ) );
bool check_speedload  args( ( CHAR_DATA *ch, OBJ_DATA *weapon ) );
bool race_restricted  args( ( int race, int wearloc ) );
bool is_droid         args( ( CHAR_DATA *ch ) );

/* Grenade triggers */
#define TRIGGER_TIMED             BV00
#define TRIGGER_SAFETY            BV01
#define TRIGGER_SENSITIVE         BV02
#define TRIGGER_KILLJOY           BV03
#define TRIGGER_PROXIMITY         BV04
#define TRIGGER_REMOTE            BV05
#define TRIGGER_SAFELINK          BV06

/* mud_comm.c */
char *   mprog_type_to_name   args( ( int type ) );
void make_butt    args( ( OBJ_DATA *obj ) );

/* mud_prog.c */
#ifdef DUNNO_STRSTR
char *  strstr                  args ( (const char *s1, const char *s2 ) );
#endif

void  mprog_wordlist_check    args ( ( char * arg, CHAR_DATA *mob,
                        CHAR_DATA* actor, OBJ_DATA* object,
               void* vo, int type ) );
void  mprog_percent_check     args ( ( CHAR_DATA *mob, CHAR_DATA* actor,
               OBJ_DATA* object, void* vo,
               int type ) );
void  mprog_act_trigger       args ( ( char* buf, CHAR_DATA* mob,
                              CHAR_DATA* ch, OBJ_DATA* obj,
               void* vo ) );
void  mprog_bribe_trigger     args ( ( CHAR_DATA* mob, CHAR_DATA* ch,
                              int amount ) );
void  mprog_entry_trigger     args ( ( CHAR_DATA* mob ) );
void  mprog_give_trigger      args ( ( CHAR_DATA* mob, CHAR_DATA* ch,
                             OBJ_DATA* obj ) );
void  mprog_greet_trigger     args ( ( CHAR_DATA* mob ) );
void    mprog_fight_trigger     args ( ( CHAR_DATA* mob, CHAR_DATA* ch ) );
void    mprog_hitprcnt_trigger  args ( ( CHAR_DATA* mob, CHAR_DATA* ch ) );
void    mprog_death_trigger     args ( ( CHAR_DATA *killer, CHAR_DATA* mob ) );
void    mprog_random_trigger    args ( ( CHAR_DATA* mob ) );
void    mprog_speech_trigger    args ( ( char* txt, CHAR_DATA* mob ) );
void    mprog_script_trigger    args ( ( CHAR_DATA *mob ) );
void    mprog_time_trigger      args ( ( CHAR_DATA *mob ) );
void    progbug                 args( ( char *str, CHAR_DATA *mob ) );
void  rset_supermob     args( ( ROOM_INDEX_DATA *room) );
void  release_supermob  args( ( ) );
void    oprog_fight_trigger     args( ( OBJ_DATA *obj ) );
void    oprog_fight_handler     args( ( CHAR_DATA *ch ) );

/* player.c */
void   set_title                 args( ( CHAR_DATA *ch, char *title ) );
void   save_account              args( ( ACCOUNT_DATA *account ) );
void   update_account            args( ( CHAR_DATA *ch, ACCOUNT_DATA *account ) );
bool   load_player_account       args( ( DESCRIPTOR_DATA *d, char *argument ) );
ACCOUNT_DATA * load_player_account_only  args( ( char *argument ) );
void   fix_known_languages       args( ( CHAR_DATA *ch ) );
sh_int get_primary_ability       args( ( sh_int class ) );

/* skills.c */
bool  check_skill          args( ( CHAR_DATA *ch, char *command, char *argument ) );
void  learn_from_success   args( ( CHAR_DATA *ch, int sn ) );
void  learn_from_failure   args( ( CHAR_DATA *ch, int sn ) );
void  do_hijack_msg        args( ( ROOM_INDEX_DATA *room, int alarm, SHIP_DATA *ship) );
bool  check_parry          args( ( CHAR_DATA *ch, CHAR_DATA *victim, int type, int attack, int sn ) );
bool  check_dodge          args( ( CHAR_DATA *ch, CHAR_DATA *victim, int type, int attack, int sn ) );
bool  check_duck           args( ( CHAR_DATA *ch, CHAR_DATA *victim, int type, int attack, int sn ) );
bool  check_grip           args( ( CHAR_DATA *ch, CHAR_DATA *victim, OBJ_DATA *weapon ) );
void  disarm               args( ( CHAR_DATA *ch, CHAR_DATA *victim) );
void  trip                 args( ( CHAR_DATA *ch, CHAR_DATA *victim) );
void  skill_use_xp         args( ( CHAR_DATA *ch, int sn ) );
int   get_skill_percent    args( ( CHAR_DATA *ch, int sn ) );
bool  knows_skill          args( ( CHAR_DATA *ch, int sn ) );
/* handler.c */
bool is_wizvis( CHAR_DATA *ch , CHAR_DATA *victim );
void    explode         args( ( OBJ_DATA *obj ) );
int   get_exp     args( ( CHAR_DATA *ch , int ability ) );
int   get_exp_worth  args( ( CHAR_DATA *ch ) );
int   exp_level   args( ( sh_int level ) );
sh_int   get_trust   args( ( CHAR_DATA *ch ) );
sh_int   get_age     args( ( CHAR_DATA *ch ) );
void     do_reset_age  args( ( CHAR_DATA *ch, char *argument) );
sh_int   get_curr_str   args( ( CHAR_DATA *ch ) );
sh_int   get_curr_int   args( ( CHAR_DATA *ch ) );
sh_int   get_curr_wis   args( ( CHAR_DATA *ch ) );
sh_int   get_curr_dex   args( ( CHAR_DATA *ch ) );
sh_int   get_curr_con   args( ( CHAR_DATA *ch ) );
sh_int   get_curr_cha   args( ( CHAR_DATA *ch ) );
sh_int  get_curr_lck args( ( CHAR_DATA *ch ) );
sh_int  get_curr_frc args( ( CHAR_DATA *ch ) );
bool  can_take_proto args( ( CHAR_DATA *ch ) );
int   can_carry_n args( ( CHAR_DATA *ch ) );
int   can_carry_w args( ( CHAR_DATA *ch ) );
bool  is_name     args( ( const char *str, char *namelist ) );
bool  is_name_prefix args( ( const char *str, char *namelist ) );
bool  nifty_is_name  args( ( char *str, char *namelist ) );
bool  nifty_is_name_prefix args( ( char *str, char *namelist ) );
void  affect_modify  args( ( CHAR_DATA *ch, AFFECT_DATA *paf, bool fAdd ) );
void  affect_to_char args( ( CHAR_DATA *ch, AFFECT_DATA *paf ) );
void  affect_remove  args( ( CHAR_DATA *ch, AFFECT_DATA *paf ) );
void  affect_strip   args( ( CHAR_DATA *ch, int sn ) );
bool  is_affected args( ( CHAR_DATA *ch, int sn ) );
void  affect_join args( ( CHAR_DATA *ch, AFFECT_DATA *paf ) );
void  char_from_room args( ( CHAR_DATA *ch ) );
void  char_to_room   args( ( CHAR_DATA *ch, ROOM_INDEX_DATA *pRoomIndex ) );
OD *  obj_to_char args( ( OBJ_DATA *obj, CHAR_DATA *ch ) );
void  obj_from_char  args( ( OBJ_DATA *obj ) );
int   apply_ac args( ( OBJ_DATA *obj, int iWear ) );
OD *  get_eq_char args( ( CHAR_DATA *ch, int iWear ) );
void  equip_char  args( ( CHAR_DATA *ch, OBJ_DATA *obj, int iWear ) );
void  unequip_char   args( ( CHAR_DATA *ch, OBJ_DATA *obj ) );
int   count_obj_list args( ( OBJ_INDEX_DATA *obj, OBJ_DATA *list ) );
void  obj_from_room  args( ( OBJ_DATA *obj ) );
OD *  obj_to_room args( ( OBJ_DATA *obj, ROOM_INDEX_DATA *pRoomIndex ) );
OD *  obj_to_obj  args( ( OBJ_DATA *obj, OBJ_DATA *obj_to ) );
void  obj_from_obj   args( ( OBJ_DATA *obj ) );
void  extract_obj args( ( OBJ_DATA *obj ) );
void  extract_exit   args( ( ROOM_INDEX_DATA *room, EXIT_DATA *pexit ) );
void  extract_room   args( ( ROOM_INDEX_DATA *room ) );
void  clean_room  args( ( ROOM_INDEX_DATA *room ) );
void  clean_obj   args( ( OBJ_INDEX_DATA *obj ) );
void  clean_mob   args( ( MOB_INDEX_DATA *mob ) );
void  clean_resets   args( ( AREA_DATA *tarea ) );
void  extract_char   args( ( CHAR_DATA *ch, bool fPull ) );
CD *  get_char_room  args( ( CHAR_DATA *ch, char *argument ) );
CD *  get_char_world args( ( CHAR_DATA *ch, char *argument ) );
OD *  get_obj_type   args( ( OBJ_INDEX_DATA *pObjIndexData ) );
OD *  get_obj_list   args( ( CHAR_DATA *ch, char *argument,
             OBJ_DATA *list ) );
OD *  get_obj_list_rev args( ( CHAR_DATA *ch, char *argument,
             OBJ_DATA *list ) );
OD *  get_obj_carry  args( ( CHAR_DATA *ch, char *argument ) );
OD *  get_obj_wear   args( ( CHAR_DATA *ch, char *argument ) );
OD *  get_obj_here   args( ( CHAR_DATA *ch, char *argument ) );
OD *  get_obj_world  args( ( CHAR_DATA *ch, char *argument ) );
int   get_obj_number args( ( OBJ_DATA *obj ) );
int   get_obj_weight args( ( OBJ_DATA *obj ) );
bool  room_is_dark   args( ( ROOM_INDEX_DATA *pRoomIndex ) );
bool  room_is_private   args( ( CHAR_DATA *ch, ROOM_INDEX_DATA *pRoomIndex ) );
bool  can_see     args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
bool  can_see_obj args( ( CHAR_DATA *ch, OBJ_DATA *obj ) );
bool  can_drop_obj   args( ( CHAR_DATA *ch, OBJ_DATA *obj ) );
char *   item_type_name args( ( OBJ_DATA *obj ) );
char *   affect_loc_name   args( ( int location ) );
char *   affect_bit_name   args( ( int vector ) );
char *   extra_bit_name args( ( int extra_flags ) );
char *   magic_bit_name args( ( int magic_flags ) );
ch_ret   check_for_trap args( ( CHAR_DATA *ch, OBJ_DATA *obj, int flag ) );
ch_ret   check_room_for_traps args( ( CHAR_DATA *ch, int flag ) );
bool  is_trapped  args( ( OBJ_DATA *obj ) );
OD *  get_trap args( ( OBJ_DATA *obj ) );
ch_ret   spring_trap     args( ( CHAR_DATA *ch, OBJ_DATA *obj ) );
void  name_stamp_stats args( ( CHAR_DATA *ch ) );
void  fix_char args( ( CHAR_DATA *ch ) );
void  showaffect  args( ( CHAR_DATA *ch, AFFECT_DATA *paf ) );
void  set_cur_obj args( ( OBJ_DATA *obj ) );
bool  obj_extracted  args( ( OBJ_DATA *obj ) );
void  queue_extracted_obj  args( ( OBJ_DATA *obj ) );
void  clean_obj_queue   args( ( void ) );
void  set_cur_char   args( ( CHAR_DATA *ch ) );
bool  char_died   args( ( CHAR_DATA *ch ) );
void  queue_extracted_char args( ( CHAR_DATA *ch, bool extract ) );
void  clean_char_queue  args( ( void ) );
void  add_timer   args( ( CHAR_DATA *ch, sh_int type, sh_int count, DO_FUN *fun, int value ) );
TIMER * get_timerptr args( ( CHAR_DATA *ch, sh_int type ) );
sh_int   get_timer   args( ( CHAR_DATA *ch, sh_int type ) );
void  extract_timer  args( ( CHAR_DATA *ch, TIMER *timer ) );
void  remove_timer   args( ( CHAR_DATA *ch, sh_int type ) );
bool  in_soft_range  args( ( CHAR_DATA *ch, AREA_DATA *tarea ) );
bool  in_hard_range  args( ( CHAR_DATA *ch, AREA_DATA *tarea ) );
bool  chance   args( ( CHAR_DATA *ch, sh_int percent ) );
bool  chance_attrib  args( ( CHAR_DATA *ch, sh_int percent, sh_int attrib ) );
OD *  clone_object   args( ( OBJ_DATA *obj ) );
void  split_obj   args( ( OBJ_DATA *obj, int num ) );
void  separate_obj   args( ( OBJ_DATA *obj ) );
bool  empty_obj   args( ( OBJ_DATA *obj, OBJ_DATA *destobj,
            ROOM_INDEX_DATA *destroom ) );
OD *  find_obj args( ( CHAR_DATA *ch, char *argument,
            bool carryonly ) );
bool  ms_find_obj args( ( CHAR_DATA *ch ) );
void  worsen_mental_state args( ( CHAR_DATA *ch, int mod ) );
void  better_mental_state args( ( CHAR_DATA *ch, int mod ) );
void  boost_economy  args( ( AREA_DATA *tarea, int gold ) );
void  lower_economy  args( ( AREA_DATA *tarea, int gold ) );
void  economize_mobgold args( ( CHAR_DATA *mob ) );
bool  economy_has args( ( AREA_DATA *tarea, int gold ) );
void  add_kill args( ( CHAR_DATA *ch, CHAR_DATA *mob ) );
int   times_killed   args( ( CHAR_DATA *ch, CHAR_DATA *mob ) );
char *punct_int      args( ( const int value ) );
void start_watching  args( ( CHAR_DATA *ch, ROOM_INDEX_DATA *room ) );
void stop_watching   args( ( CHAR_DATA *ch ) );

/* interp.c */
bool  check_pos   args( ( CHAR_DATA *ch, sh_int position ) );
void  interpret   args( ( CHAR_DATA *ch, char *argument ) );
bool  is_number   args( ( char *arg ) );
int   number_argument   args( ( char *argument, char *arg ) );
char *   one_argument   args( ( char *argument, char *arg_first ) );
char *   one_argument2  args( ( char *argument, char *arg_first ) );
ST *  find_social args( ( char *command ) );
CMDTYPE *find_command   args( ( char *command ) );
void  hash_commands  args( ( ) );
void  start_timer args( ( struct timeval *stime ) );
time_t   end_timer   args( ( struct timeval *stime ) );
void  send_timer  args( ( struct timerset *vtime, CHAR_DATA *ch ) );
void  update_userec  args( ( struct timeval *time_used,
            struct timerset *userec ) );

/* magic.c */
bool  process_spell_components args( ( CHAR_DATA *ch, int sn ) );
int   ch_slookup  args( ( CHAR_DATA *ch, const char *name ) );
int   find_spell  args( ( CHAR_DATA *ch, const char *name, bool know ) );
int   find_skill  args( ( CHAR_DATA *ch, const char *name, bool know ) );
int   find_weapon args( ( CHAR_DATA *ch, const char *name, bool know ) );
int   find_tongue args( ( CHAR_DATA *ch, const char *name, bool know ) );
int   skill_lookup   args( ( const char *name ) );
int   herb_lookup args( ( const char *name ) );
int   explosive_lookup args( ( const char *name ) );
int   medicine_lookup  args( ( const char *name ) );
int   personal_lookup   args( ( CHAR_DATA *ch, const char *name ) );
int   slot_lookup args( ( int slot ) );
int   hslot_lookup args( ( int slot ) );
int   eslot_lookup args( ( int slot ) );
int   mslot_lookup args( ( int slot ) );
void  failed_casting args( ( SKILLTYPE *skill, CHAR_DATA *ch, CHAR_DATA *victim, OBJ_DATA *obj ) );
void  immune_casting args( ( SKILLTYPE *skill, CHAR_DATA *ch, CHAR_DATA *victim, OBJ_DATA *obj ) );
void  successful_casting args( ( SKILLTYPE *skill, CHAR_DATA *ch, CHAR_DATA *victim, OBJ_DATA *obj ) );
void  shift_alignment args( ( CHAR_DATA *ch, int sn ) );

int   bsearch_skill  args( ( const char *name, int first, int top ) );
int   bsearch_skill_exact args( ( const char *name, int first, int top ) );
bool  saves_poison_death   args( ( int level, CHAR_DATA *victim ) );
bool  saves_wand     args( ( int level, CHAR_DATA *victim ) );
bool  saves_para_petri  args( ( int level, CHAR_DATA *victim ) );
bool  saves_breath      args( ( int level, CHAR_DATA *victim ) );
bool  saves_spell_staff args( ( int level, CHAR_DATA *victim ) );
ch_ret   obj_cast_spell args( ( int sn, int level, CHAR_DATA *ch, CHAR_DATA *victim, OBJ_DATA *obj ) );
int   dice_parse  args( (CHAR_DATA *ch, int level, char *exp) );
SK *  get_skilltype  args( ( int sn ) );
bool    check_save      args( ( int sn, int level, CHAR_DATA *ch, CHAR_DATA *victim ) );
ch_ret  spell_affectchar args( ( int sn, int level, CHAR_DATA *ch, void *vo ) );

/* request.c */
void  init_request_pipe args( ( void ) );
void  check_requests    args( ( void ) );

/* save.c */
/* object saving defines for fread/write_obj. -- Altrag */
#define OS_CARRY  0
#define OS_CORPSE 1
void  save_char_obj  args( ( CHAR_DATA *ch ) );
void  save_clone  args( ( CHAR_DATA *ch ) );
bool  load_char_obj  args( ( DESCRIPTOR_DATA *d, char *name, bool preload ) );
void  set_alarm   args( ( long seconds ) );
void  requip_char args( ( CHAR_DATA *ch ) );
void    fwrite_obj      args( ( CHAR_DATA *ch,  OBJ_DATA  *obj, FILE *fp, 
            int iNest, sh_int os_type ) );
void  fread_obj   args( ( CHAR_DATA *ch,  FILE *fp, sh_int os_type ) );
void  de_equip_char  args( ( CHAR_DATA *ch ) );
void  re_equip_char  args( ( CHAR_DATA *ch ) );
void  save_home   args( ( CHAR_DATA *ch ) );

/* shops.c */
long     get_value   args( ( OBJ_DATA * obj ) );

/* special.c */
SF *  spec_lookup args( ( const char *name ) );
char *   lookup_spec args( ( SPEC_FUN *special ) );

/* tables.c */
int   get_skill   args( ( char *skilltype ) );
char *   spell_name  args( ( SPELL_FUN *spell ) );
char *   skill_name  args( ( DO_FUN *skill ) );
void  load_skill_table args( ( void ) );
void  save_skill_table args( ( void ) );
void  sort_skill_table args( ( void ) );
void  load_socials   args( ( void ) );
void  save_socials   args( ( void ) );
void  load_commands  args( ( void ) );
void  save_commands  args( ( void ) );
SPELL_FUN *spell_function args( ( char *name ) );
DO_FUN *skill_function  args( ( char *name ) );
void  load_herb_table   args( ( void ) );
void  save_herb_table   args( ( void ) );
void  load_explosive_table args( ( void ) );
void  save_explosive_table args( ( void ) );
void  load_medicine_table args( ( void ) );
void  save_medicine_table args( ( void ) );

/* track.c */
void  found_prey  args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
void  hunt_victim args( ( CHAR_DATA *ch) );

/* update.c */
void  advance_level  args( ( CHAR_DATA *ch , int ability ) );
void  deadvance_level args( ( CHAR_DATA *ch , int ability ) );
void  gain_exp args( ( CHAR_DATA *ch, int gain , int ability) );
void  gain_condition args( ( CHAR_DATA *ch, int iCond, int value ) );
void  update_handler args( ( void ) );
void  reboot_check   args( ( time_t reset ) );
#if 0
void    reboot_check    args( ( char *arg ) );
#endif
void    auction_update  args( ( void ) );
void  remove_portal  args( ( OBJ_DATA *portal ) );
int max_level( CHAR_DATA *ch, int ability);
void weather_update args ( ( void ) );
void    update_cargo_costs args ( ( PLANET_DATA *planet ) );
void    time_update     args( ( void ) );       /* FB */
void    force_roll      args( ( CHAR_DATA *ch ) );

/* hashstr.c */
char *   str_alloc   args( ( char *str ) );
char *   quick_link  args( ( char *str ) );
int   str_free args( ( char *str ) );
void  show_hash   args( ( int count ) );
char *   hash_stats  args( ( void ) );
char *   check_hash  args( ( char *str ) );
void  hash_dump   args( ( int hash ) );
void  show_high_hash args( ( int top ) );

/* newscore.c */
char *  get_race  args( (CHAR_DATA *ch) );

#undef   SK
#undef   CO
#undef   ST
#undef   CD
#undef   MID
#undef   OD
#undef   OID
#undef   RID
#undef   SF
#undef   BD 
#undef   CL
#undef   EDD
#undef   RD
#undef   ED

/*
 *
 *  New Build Interface Stuff Follows
 *
 */


/*
 *  Data for a menu page
 */
struct   menu_data
{
    char    *sectionNum;
    char    *charChoice;
    int        x;
    int        y;
    char    *outFormat;
    void    *data;
    int        ptrType;
    int        cmdArgs;
    char    *cmdString;
};

extern      MENU_DATA      room_page_a_data[];
extern      MENU_DATA      room_page_b_data[];
extern      MENU_DATA      room_page_c_data[];
extern      MENU_DATA      room_help_page_data[];

extern      MENU_DATA      mob_page_a_data[];
extern      MENU_DATA      mob_page_b_data[];
extern      MENU_DATA      mob_page_c_data[];
extern      MENU_DATA      mob_page_d_data[];
extern      MENU_DATA      mob_page_e_data[];
extern      MENU_DATA      mob_page_f_data[];
extern      MENU_DATA      mob_help_page_data[];

extern      MENU_DATA      obj_page_a_data[];
extern      MENU_DATA      obj_page_b_data[];
extern      MENU_DATA      obj_page_c_data[];
extern      MENU_DATA      obj_page_d_data[];
extern      MENU_DATA      obj_page_e_data[];
extern      MENU_DATA      obj_help_page_data[];

extern      MENU_DATA      control_page_a_data[];
extern      MENU_DATA      control_help_page_data[];

extern   const   char    room_page_a[];
extern   const   char    room_page_b[];
extern   const   char    room_page_c[];
extern   const   char    room_help_page[];

extern   const   char    obj_page_a[];
extern   const   char    obj_page_b[];
extern   const   char    obj_page_c[];
extern   const   char    obj_page_d[];
extern   const   char    obj_page_e[];
extern   const   char    obj_help_page[];

extern   const   char    mob_page_a[];
extern   const   char    mob_page_b[];
extern   const   char    mob_page_c[];
extern   const   char    mob_page_d[];
extern   const   char    mob_page_e[];
extern   const   char    mob_page_f[];
extern   const   char    mob_help_page[];
extern   const   char *  npc_sex[3];
extern   const   char *  ris_strings[];

extern   const   char    control_page_a[];
extern   const   char    control_help_page[];

#define SH_INT 1
#define INT 2
#define CHAR 3
#define STRING 4
#define SPECIAL 5


#define NO_PAGE    0
#define MOB_PAGE_A 1
#define MOB_PAGE_B 2
#define MOB_PAGE_C 3
#define MOB_PAGE_D 4
#define MOB_PAGE_E 5
#define MOB_PAGE_F 17
#define MOB_HELP_PAGE 14
#define ROOM_PAGE_A 6
#define ROOM_PAGE_B 7
#define ROOM_PAGE_C 8
#define ROOM_HELP_PAGE 15
#define OBJ_PAGE_A 9
#define OBJ_PAGE_B 10
#define OBJ_PAGE_C 11
#define OBJ_PAGE_D 12
#define OBJ_PAGE_E 13
#define OBJ_HELP_PAGE 16
#define CONTROL_PAGE_A 18
#define CONTROL_HELP_PAGE 19

#define NO_TYPE   0
#define MOB_TYPE  1
#define OBJ_TYPE  2
#define ROOM_TYPE 3
#define CONTROL_TYPE 4

#define SUB_NORTH DIR_NORTH
#define SUB_EAST  DIR_EAST
#define SUB_SOUTH DIR_SOUTH
#define SUB_WEST  DIR_WEST
#define SUB_UP    DIR_UP
#define SUB_DOWN  DIR_DOWN
#define SUB_NE    DIR_NORTHEAST
#define SUB_NW    DIR_NORTHWEST
#define SUB_SE    DIR_SOUTHEAST
#define SUB_SW    DIR_SOUTHWEST

/*
 * defines for use with this get_affect function
 */

#define RIS_000      BV00
#define RIS_R00      BV01
#define RIS_0I0      BV02
#define RIS_RI0      BV03
#define RIS_00S      BV04
#define RIS_R0S      BV05
#define RIS_0IS      BV06
#define RIS_RIS      BV07

#define GA_AFFECTED  BV09
#define GA_RESISTANT BV10
#define GA_IMMUNE BV11
#define GA_SUSCEPTIBLE  BV12
#define GA_RIS          BV30


/*
 * mudprograms stuff
 */
extern   CHAR_DATA *supermob;

void oprog_speech_trigger( char *txt, CHAR_DATA *ch );
void oprog_random_trigger( OBJ_DATA *obj );
void oprog_wear_trigger( CHAR_DATA *ch, OBJ_DATA *obj );
bool oprog_use_trigger( CHAR_DATA *ch, OBJ_DATA *obj, 
                        CHAR_DATA *vict, OBJ_DATA *targ, void *vo );
void oprog_remove_trigger( CHAR_DATA *ch, OBJ_DATA *obj );
void oprog_sac_trigger( CHAR_DATA *ch, OBJ_DATA *obj );
void oprog_damage_trigger( CHAR_DATA *ch, OBJ_DATA *obj );
void oprog_repair_trigger( CHAR_DATA *ch, OBJ_DATA *obj );
void oprog_drop_trigger( CHAR_DATA *ch, OBJ_DATA *obj );
void oprog_zap_trigger( CHAR_DATA *ch, OBJ_DATA *obj );
char *oprog_type_to_name( int type );

/*
 * MUD_PROGS START HERE
 * (object stuff)
 */
void oprog_greet_trigger( CHAR_DATA *ch );
void oprog_speech_trigger( char *txt, CHAR_DATA *ch );
void oprog_random_trigger( OBJ_DATA *obj );
void oprog_random_trigger( OBJ_DATA *obj );
void oprog_remove_trigger( CHAR_DATA *ch, OBJ_DATA *obj );
void oprog_sac_trigger( CHAR_DATA *ch, OBJ_DATA *obj );
void oprog_get_trigger( CHAR_DATA *ch, OBJ_DATA *obj );
void oprog_damage_trigger( CHAR_DATA *ch, OBJ_DATA *obj );
void oprog_repair_trigger( CHAR_DATA *ch, OBJ_DATA *obj );
void oprog_drop_trigger( CHAR_DATA *ch, OBJ_DATA *obj );
void oprog_examine_trigger( CHAR_DATA *ch, OBJ_DATA *obj );
void oprog_zap_trigger( CHAR_DATA *ch, OBJ_DATA *obj );
void oprog_pull_trigger( CHAR_DATA *ch, OBJ_DATA *obj );
void oprog_push_trigger( CHAR_DATA *ch, OBJ_DATA *obj );
void oprog_destroy_trigger( CHAR_DATA *ch, OBJ_DATA *obj );

/* mud prog defines */

#define ERROR_PROG        -1
#define IN_FILE_PROG       0
#define ACT_PROG           BV00
#define SPEECH_PROG        BV01
#define RAND_PROG          BV02
#define FIGHT_PROG         BV03
#define RFIGHT_PROG        BV03
#define DEATH_PROG         BV04
#define RDEATH_PROG        BV04
#define HITPRCNT_PROG      BV05
#define ENTRY_PROG         BV06
#define ENTER_PROG         BV06
#define GREET_PROG         BV07
#define RGREET_PROG     BV07
#define OGREET_PROG        BV07
#define ALL_GREET_PROG     BV08
#define GIVE_PROG    BV09
#define BRIBE_PROG      BV10
/*
#define HOUR_PROG    BV11
 * Supposedly ran progs for an entire hour, i.e. each update 
 * cycle. Removed, as time_prog accomplishes the hourly goal.
 * I'm replacing it with a minute prog,
 * -Lajos 
 */
#define MINUTE_PROG  BV11
#define TIME_PROG    BV12
#define WEAR_PROG          BV13  
#define REMOVE_PROG        BV14  
#define SAC_PROG           BV15  
#define LOOK_PROG          BV16  
#define EXA_PROG           BV17  
#define ZAP_PROG           BV18  
#define GET_PROG     BV19  
#define DROP_PROG    BV20  
#define DAMAGE_PROG     BV21  
#define REPAIR_PROG     BV22  
/* Unusued and uncoded
#define RANDIW_PROG     BV23
 */
#define DESTROY_PROG    BV23 /*Replacement, for when objects break */  
#define SPEECHIW_PROG      BV24  
#define PULL_PROG    BV25  
#define PUSH_PROG    BV26  
#define SLEEP_PROG         BV27  
#define REST_PROG          BV28  
#define LEAVE_PROG         BV29
#define SCRIPT_PROG     BV30
#define USE_PROG           BV31

void rprog_leave_trigger( CHAR_DATA *ch );
void rprog_enter_trigger( CHAR_DATA *ch );
void rprog_sleep_trigger( CHAR_DATA *ch );
void rprog_rest_trigger( CHAR_DATA *ch );
void rprog_rfight_trigger( CHAR_DATA *ch );
void rprog_death_trigger( CHAR_DATA *killer, CHAR_DATA *ch );
void rprog_speech_trigger( char *txt, CHAR_DATA *ch );
void rprog_random_trigger( CHAR_DATA *ch );
void rprog_time_trigger( CHAR_DATA *ch );
void rprog_hour_trigger( CHAR_DATA *ch );
char *rprog_type_to_name( int type );

#define OPROG_ACT_TRIGGER
#ifdef OPROG_ACT_TRIGGER
void oprog_act_trigger( char *buf, OBJ_DATA *mobj, CHAR_DATA *ch,
         OBJ_DATA *obj, void *vo );
#endif
#define RPROG_ACT_TRIGGER
#ifdef RPROG_ACT_TRIGGER
void rprog_act_trigger( char *buf, ROOM_INDEX_DATA *room, CHAR_DATA *ch,
         OBJ_DATA *obj, void *vo );
#endif


#define send_to_char  send_to_char_color
#define send_to_pager send_to_pager_color
