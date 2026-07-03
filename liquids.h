/****************************************************************************
 * [S]imulated [M]edieval [A]dventure multi[U]ser [G]ame      |   \\._.//   *
 * -----------------------------------------------------------|   (0...0)   *
 * SMAUG 1.4 (C) 1994, 1995, 1996, 1998  by Derek Snider      |    ).:.(    *
 * -----------------------------------------------------------|    {o o}    *
 * SMAUG code team: Thoric, Altrag, Blodkai, Narn, Haus,      |   / ' ' \   *
 * Scryn, Rennard, Swordbearer, Gorog, Grishnakh, Nivek,      |~'~.VxvxV.~'~*
 * Tricops and Fireblade                                      |             *
 * ------------------------------------------------------------------------ *
 * Merc 2.1 Diku Mud improvments copyright (C) 1992, 1993 by Michael        *
 * Chastain, Michael Quan, and Mitchell Tse.                                *
 * Original Diku Mud copyright (C) 1990, 1991 by Sebastian Hammer,          *
 * Michael Seifert, Hans Henrik St{rfeldt, Tom Madsen, and Katja Nyboe.     *
 * ------------------------------------------------------------------------ *
 *		         	Liquidtable Headerfile                      *
 *                          by Noplex (noplex@crimsonblade.org)		    *
 ****************************************************************************
 * 	                       Version History      			    *
 ****************************************************************************
 *  (v1.0) - Liquidtable converted into linked list, original 15 Smaug liqs *
 *           now read from a .dat file in /system                           *
 *  (v1.5) - OLC support added to create, edit, and delete liquids while    *
 *           the game is still running, automatic edit.                     *
 *  (v2.0) - Mixture support code added. Liquids can now be mixed with      *
 *           other liquids to form a result.        			    *
 *  (v2.2) - Liquid statistics command added (liquids) shows all information*
 *           about the given liquid.					    *
 *  (v2.3) - OLC addition for mixtures.					    *
 *  (v2.4) - Mixtures are now saved into a seperate file and one linked list*
 *           because of some saving and loading issues. All the code has    *
 *           been modified to accept the new format. "liq_can_mix" function *
 *           introduced. "mix" command introduced to mix liquids.           *
 *  (v2.5) - Thanks to Samson for some polishing and bugfixing, we now have *
 *           a (hopefully) fully funcitonal copy =).                        *
 *  (v2.6) - "Fill" and "Empty" functions have been fixed to allow for the  *
 *           new liquidsystem.				                    *
 *  (v2.7) - Forgot to fix blood support... fixed.			    *
 *         - IS_VAMPIRE ifcheck placed in do_drink			    * 
 *  	   - Blood fix for blood on the ground				    *
 ****************************************************************************/

#define LIQUIDSYSTEM

#define TOP_MOD_NUM      4
#define MAX_COND_VAL     2880
#define MAX_DRUNK_VAL    720
#define COND_BONUS_ONE   720
#define COND_BONUS_TWO   1440
#define COND_BONUS_THREE 2160

typedef enum
{
   LIQ_NORMAL, LIQ_ALCOHOL, LIQ_POISON, LIQ_UNUSED, LIQ_TOP
} liquids;

extern char *const liquid_types[];

typedef struct		liquid_data		LIQUID_DATA;
typedef struct 		liquid_mixture_list	LIQUID_MIXTURE_LIST;

/*
 * Structures for liquids and mixtures
 */
struct liquid_mixture_list
{
	LIQUID_MIXTURE_LIST 	*next;
	LIQUID_MIXTURE_LIST	*prev;
	char	*name;
	int	with1;
	int	with2;
	int	into;
};

struct liquid_data 
{
	LIQUID_DATA 	*next;
	LIQUID_DATA 	*prev;
	char 		*name;
	char		*shortdesc;
	char		*color;
	int		vnum;
	int		type;
	sh_int	        mod[4];
};

LIQUID_DATA *first_liquid;
LIQUID_DATA *last_liquid;
LIQUID_MIXTURE_LIST *first_mixture;
LIQUID_MIXTURE_LIST *last_mixture;

/* OLC */
DECLARE_DO_FUN( do_setliquid );
DECLARE_DO_FUN( do_setmixture );
DECLARE_DO_FUN( do_liquids );

/* funcs */
DECLARE_DO_FUN( do_mixliquid );

/* saving/loading */
void load_liquids( void );
void save_liquids( void );
void load_mixtures( void );
void save_mixtures( void );

/* lookup functions */
LIQUID_DATA *get_liq_name( char *argument );
LIQUID_DATA *check_liquid( char *argument );
LIQUID_DATA *get_liq_index( int vnum );
LIQUID_MIXTURE_LIST *get_mix_name( char *argument );
