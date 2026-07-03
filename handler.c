/***************************************************************************
*                           STAR WARS REALITY 1.0                          *
*--------------------------------------------------------------------------*
* Star Wars Reality Code Additions and changes from the Smaug Code         *
* copyright (c) 1997 by Sean Cooper                                        *
* -------------------------------------------------------------------------*
* Starwars and Starwars Names copyright(c) Lucas Film Ltd.                 *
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
*		        Main structure manipulation module		   *
****************************************************************************/

#include <sys/types.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "mud.h"

#define BFS_MARK         BV01

extern int		top_exit;
extern int		top_ed;
extern int		top_affect;
extern int		cur_qobjs;
extern int		cur_qchars;
extern CHAR_DATA *	gch_prev;
extern OBJ_DATA  *	gobj_prev;

int                     queued_explosives = 0;
OBJ_DATA                *queued_bombs;
OBJ_DATA                *cur_explosion;

CHAR_DATA	*cur_char;
ROOM_INDEX_DATA	*cur_room;
bool		 cur_char_died;
ch_ret		 global_retcode;

int		 cur_obj;
int		 cur_obj_serial;
bool		 cur_obj_extracted;
obj_ret		 global_objcode;

bool is_wizvis( CHAR_DATA *ch , CHAR_DATA *victim );
void do_reset_age( CHAR_DATA *ch, char *argument);
char *punct_int      args( ( const int value ) );


OBJ_DATA *group_object( OBJ_DATA *obj1, OBJ_DATA *obj2 );

bool obj_detonated( OBJ_DATA *obj );
void queue_explosion( OBJ_DATA *obj );
void next_detonation();
void room_explode( OBJ_DATA *obj , CHAR_DATA *xch, ROOM_INDEX_DATA *room );
void room_explode_1( OBJ_DATA *obj , CHAR_DATA *xch, ROOM_INDEX_DATA *room , int blast );
void room_explode_2( ROOM_INDEX_DATA *room , int blast );

void  explode( OBJ_DATA *obj )
{
   ROOM_INDEX_DATA *room;
   CHAR_DATA *xch = NULL;
   bool held = FALSE;
   DESCRIPTOR_DATA *d;
   OBJ_DATA * in_obj, *next_obj;
   int dam;
   bool open_container = FALSE;

   separate_obj( obj );

   if ( obj->armed_by && obj->armed_by[0] != '\0' )
   {   
       /* We'll only hate players not mobs... */
       for ( d = first_descriptor; d; d = d->next )
       {
          if(d->connected != CON_PLAYING
          && d->connected != CON_EDITING
          && d->connected != CON_SELF_DESTRUCT )
             continue;
          if( nifty_is_name(obj->armed_by, d->character->name) )
             xch = d->character;
       }
   }

   if( obj->item_type == ITEM_TRAP ) /* Fix the exploding traps */
   {
      obj->item_type = ITEM_GRENADE;
      obj->value[0] = obj->value[1]; /* Damage */
      obj->value[2] = obj->value[5]; /* Range */
      obj->value[3] = obj->value[4]; /* Type */
   }
   if ( obj->carried_by )
   {
      act( AT_WHITE, "$p detonates in $n's hands!", obj->carried_by, obj, NULL, TO_ROOM );
      act( AT_WHITE, "$p blasts you with shrapnel as it detonates in your grasp!", obj->carried_by, obj, NULL, TO_CHAR );
      room = obj->carried_by->in_room;
      held = TRUE;
   }
   else if ( obj->in_room )
      room = obj->in_room;
   else if ( obj->in_obj )
   {
      /* Blowing up the objects its in, not a bad idea.
       * Let's refine it though, if the object is open, it does not contain the blast at all.
       * What I mean is, that it must go to the room. Being in a bag like this can contain it if it
       * is weak, but the damage in this function does not transfer, so bags don't really diminish
       * the blast. 
       * -Lajos
       */
      room = NULL;
      in_obj = obj->in_obj;
      dam = number_range( obj->value[0], obj->value[1] );
      next_obj = NULL;
      while( in_obj != NULL )
      {
         open_container = in_obj->item_type == ITEM_CONTAINER && !IS_SET( in_obj->value[1], CONT_CLOSED ) ? TRUE
                                                                                                          : FALSE;
         /* Is the blast contained? */
         if( open_container || dam >= 100 )
         {
            if( in_obj->in_obj )
               next_obj = in_obj->in_obj;
            if( in_obj->carried_by )
            {
               room = in_obj->carried_by->in_room;
               break;
            }
            if( in_obj->in_room )
            {
               room = in_obj->in_room;
               break;
            }
         }
         if ( room != NULL )
            break;
         /* Let's break the bag */
         if( !open_container && dam >= 100 )
         {
            while( dam >= 100 )
            {
               if( obj_extracted( in_obj ) )
                  break;
               else
                  damage_obj( in_obj );
               dam -= 100;
            }
         }
         else if (!open_container && dam < 100 )
            break;
         if( obj_extracted( in_obj ) )
            in_obj = next_obj;
         next_obj = NULL;
      }  
   }
   else
      room = NULL;

   if ( room )
   {
      if ( !held && room->first_person )
      {
         act( AT_WHITE, "$p detonates with a violent explosion and a rocking shockwave!", room->first_person , obj, NULL, TO_ROOM );
         act( AT_WHITE, "$p detonates with a violent explosion and a rocking shockwave!", room->first_person , obj, NULL, TO_CHAR );
      }
      room_explode( obj , xch, room );
   }
   cur_explosion = NULL;
   make_scraps( obj );
   next_detonation();    
}

void room_explode( OBJ_DATA *obj, CHAR_DATA *xch, ROOM_INDEX_DATA *room )
{
            int blast;
            cur_explosion = obj;
            blast = obj->value[3];
	    room_explode_1( obj , xch, room , blast );
	    room_explode_2( room , blast );
}

void room_explode_1( OBJ_DATA *obj , CHAR_DATA *xch, ROOM_INDEX_DATA *room , int blast )
{
          CHAR_DATA *rch;
	  CHAR_DATA *rnext;
	  OBJ_DATA  *robj;
          OBJ_DATA  *robj_next;
          
          int dam;
          int dam_mod;

    	  if ( IS_SET( room->room_flags, BFS_MARK ) )
    	     return;
    	  
    	  SET_BIT( room->room_flags , BFS_MARK );

          if( room->first_person )
          {
             act( AT_WHITE, "The shockwave from an explosion slams into your body, sending you tumbling!", room->first_person , obj, NULL, TO_ROOM );
  	     act( AT_WHITE, "The shockwave from an explosion slams into your body, sending you tumbling!", room->first_person, obj, NULL, TO_CHAR );                     
          }
    	  for ( rch = room->first_person ; rch ;  rch = rnext )
    	  {  
              rnext = rch->next_in_room;
              dam = number_range ( obj->value[0] , obj->value[1] );
              /* As the blast expands the damage is reduced at a proportional rate. */
              if ( dam <= 0 )
                 dam = 1;
              if( obj->value[3] ) 
              {
                 dam_mod = obj->value[3] - blast;
                 dam_mod *= 100;
                 dam = UMAX( 1, dam - dam_mod );
              }
              damage( rch, rch , dam, TYPE_EXPLOSIVE + obj->value[2] );
              if ( !char_died(rch) )
                 obj_cast_spell(TYPE_EXPLOSIVE+obj->value[2], dam, rch, rch, obj );
              if ( !char_died(rch) && (xch != NULL) )
              {
                 if ( IS_NPC( rch ) )
                 {
                    if ( IS_SET( rch->act , ACT_SENTINEL ) )
                    {
                       rch->was_sentinel = rch->in_room;
                       REMOVE_BIT( rch->act, ACT_SENTINEL );
                    }
                    start_hating( rch , xch );
    	            start_hunting( rch , xch );
   		 }
   	      } 
          }

    	  for ( robj = room->first_content; robj; robj = robj_next )        
          {        
              robj_next = robj->next_content;        
              if( ( (robj != obj && robj->item_type == ITEM_GRENADE) || robj->item_type == ITEM_LANDMINE) && robj->value[5] == 1 ) /* a live bomb */
              {
                   if( !obj_detonated( robj ) ) 
                   {   
                       /* Just in case we've got a stack of them separate them out.
                        * It will not catch all of them on the first explosion, but each 
                        * wave should find the next bomb to blow up, if it isn't queued already.
                        * -Lajos 
                        */
                       separate_obj( robj );
                       queue_explosion( robj );
                   }
              }
              else if ( robj != obj && robj->item_type != ITEM_SPACECRAFT && robj->item_type != ITEM_SCRAPS 
                && robj->item_type != ITEM_CORPSE_NPC && robj->item_type != ITEM_CORPSE_PC && robj->item_type != ITEM_DROID_CORPSE && !obj_extracted( robj ) )
                   make_scraps( robj );        
           }        
                            
           /* other rooms */          
           {
                   EXIT_DATA *pexit;
    	                        
    	            for ( pexit = room->first_exit; pexit; pexit = pexit->next )
                    {
		           if ( pexit->to_room
		           &&   pexit->to_room != room )
	    		   {	
	    		        if ( blast > 0 )
	    		            room_explode_1( obj , xch, pexit->to_room , blast-1 );
	                        else
	    		       	    echo_to_room( AT_WHITE, pexit->to_room , "You jolt from a distant shockwave dissuading from some quaking force." );          
    		           }
    		    }
           }
    	                
}

void room_explode_2( ROOM_INDEX_DATA *room , int blast )
{

    	  if ( !IS_SET( room->room_flags, BFS_MARK ) )
    	     return;
    	  
    	  REMOVE_BIT( room->room_flags , BFS_MARK );
    	                        
          if ( blast > 0 ) 
          {
                   int roomblast;
                   EXIT_DATA *pexit;
    	                        
    	            for ( pexit = room->first_exit; pexit; pexit = pexit->next )
                    {
		           if ( pexit->to_room
		           &&   pexit->to_room != room )
	    		   {	
	    		            roomblast = blast - 1;
	    		            room_explode_2( pexit->to_room , roomblast );
    		           }
    		    }
           }
    	                
}

bool is_wizvis( CHAR_DATA *ch , CHAR_DATA *victim )
{
    if ( !IS_NPC(victim)
    &&   IS_SET(victim->act, PLR_WIZINVIS)
    &&   get_trust( ch ) < victim->pcdata->wizinvis )
	return FALSE;
	
    return TRUE;
}

/*
 * Return how much exp a char has
 */
int get_exp( CHAR_DATA *ch , int ability )
{
    if ( ability >= MAX_ABILITY || ability < 0 )
      return 0;
    
    return ch->experience[ability];
}

/*
 * Calculate roughly how much experience a character is worth
 */
int get_exp_worth( CHAR_DATA *ch )
{
    int exp;

    if( IS_NPC(ch) ) 
        exp = ch->top_level * ch->top_level * 50;
    else
        exp = ch->skill_level[COMBAT_ABILITY] * ch->top_level * 50;

    exp += ch->max_hit * 2;
    exp -= (ch->armor-50) * 2;
    exp += ( ch->barenumdie * ch->baresizedie + GET_DAMROLL(ch) ) * 50;
    exp += GET_HITROLL(ch) * ch->top_level * 10;
    exp = URANGE( MIN_EXP_WORTH, exp, MAX_EXP_WORTH );

    return exp;
}

/*								-Thoric
 * Return how much experience is required for ch to get to a certain level
 */
int exp_level( sh_int level)
{
   int lvl;

   lvl = UMAX(1, level-1);
  
   return ( lvl * lvl * 500 );
}

/*
 * Get what level ch is based on exp
 */
sh_int level_exp( CHAR_DATA *ch, int exp )
{
    int x, lastx, y, tmp;

    x = LEVEL_SUPREME;
    lastx = x;
    y = 0;
    while ( !y )
    {
	tmp = exp_level( x);
	lastx = x;
	if ( tmp > exp )
	  x /= 2;
	else
	if (lastx != x )
	  x += ( x / 2 );
	else
	  y = x;
    }
    if ( y < 1 )
      y = 1;
    if ( y > LEVEL_SUPREME )
      y = LEVEL_SUPREME;
    return y;
}

/*
 * Retrieve a character's trusted level for permission checking.
 */
sh_int get_trust( CHAR_DATA *ch )
{
    if ( !ch )
       return 0;

    if ( ch->desc ) 
      if ( ch->desc->original )
	ch = ch->desc->original;

    if ( ch->trust != 0 )
	return ch->trust;

    if ( IS_NPC(ch) && ch->top_level >= LEVEL_AVATAR )
	return LEVEL_AVATAR;

    if ( ch->top_level >= LEVEL_NEOPHYTE && IS_RETIRED( ch ) )
      return LEVEL_IMMORTAL;

    return ch->top_level;
}


/*
 * Retrieve a character's age.
 */
sh_int get_age( CHAR_DATA *ch )
{
	int years;
	int months;
	if ( IS_NPC(ch) )
		return 17 + ( ch->played + (current_time - ch->logon) ) / 14400;
	if ( ch->pcdata->birthday.year <= -1 && ch->pcdata->birthday.day <= -1
		&& ch->pcdata->birthday.month <= -1 )
	{
		bug("%s doesn't have a Birthday",ch->name);
                bug("%s assigned birthday, age reset to 17.", ch->name);
		ch->pcdata->birthday.year = time_info.year;
                ch->pcdata->birthday.month = time_info.month;
                ch->pcdata->birthday.day = time_info.day;
                ch->pcdata->age = 17;
	}
	/*years = ( (time_info.year - ch->pcdata->birthday.year) + ch->pcdata->age );*/
        /* Adapted to Starwars Months Fix */
        if( ch->pcdata->birthday.month >= 10)
        {
            while( ch->pcdata->birthday.month >= 10 )
               ch->pcdata->birthday.month -= 10;
            bug("%s birthmonth no longer existant, fixed.", ch->name);
        }
	years = ( (time_info.year - ch->pcdata->birthday.year) + ch->pcdata->age );
	months = 10 + ( time_info.month - ch->pcdata->birthday.month );
	months %= 10;

	if ( time_info.day < ch->pcdata->birthday.day )
		months--;
	if ( months < 0 )
		months += 10;
	if ( time_info.month < ch->pcdata->birthday.month )
		years--;
	return years+ch->pcdata->age_mod;
}




/*
 * Retrieve character's current strength.
 */
sh_int get_curr_str( CHAR_DATA *ch )
{
    return URANGE( 3, ch->perm_str + ch->mod_str, MAX_ATTRIBUTE_SCORE );
}



/*
 * Retrieve character's current intelligence.
 */
sh_int get_curr_int( CHAR_DATA *ch )
{
    return URANGE( 3, ch->perm_int + ch->mod_int, MAX_ATTRIBUTE_SCORE );
}



/*
 * Retrieve character's current wisdom.
 */
sh_int get_curr_wis( CHAR_DATA *ch )
{
    return URANGE( 3, ch->perm_wis + ch->mod_wis, MAX_ATTRIBUTE_SCORE );
}



/*
 * Retrieve character's current dexterity.
 */
sh_int get_curr_dex( CHAR_DATA *ch )
{
    return URANGE( 3, ch->perm_dex + ch->mod_dex, MAX_ATTRIBUTE_SCORE );
}



/*
 * Retrieve character's current constitution.
 */
sh_int get_curr_con( CHAR_DATA *ch )
{
    return URANGE( 3, ch->perm_con + ch->mod_con, MAX_ATTRIBUTE_SCORE );
}

/*
 * Retrieve character's current charisma.
 */
sh_int get_curr_cha( CHAR_DATA *ch )
{
    return URANGE( 3, ch->perm_cha + ch->mod_cha, MAX_ATTRIBUTE_SCORE );
}

/*
 * Retrieve character's current luck.
 */
sh_int get_curr_lck( CHAR_DATA *ch )
{
    return URANGE( 3, ch->perm_lck + ch->mod_lck, MAX_ATTRIBUTE_SCORE );
}

sh_int get_curr_frc( CHAR_DATA *ch )
{
    return URANGE( 0 , ch->perm_frc + ch->mod_frc, MAX_ATTRIBUTE_SCORE );
}


/*
 * Retrieve a character's carry capacity.
 * Vastly reduced (finally) due to containers		-Thoric
 */
int can_carry_n( CHAR_DATA *ch )
{
    int penalty = 0;

    if ( !IS_NPC(ch) && get_trust(ch) >= LEVEL_IMMORTAL )
	return 700; /* Arbitrary number for staffers. Somewhere around 700 you're likely to disconnect yourself by checking your inventory */

    if ( IS_NPC(ch) && IS_SET(ch->act, ACT_PET) )
	return 0;

    /* arbitrary number that was raised to make it easier to 
     * setup shops.
     * -Lajos
     */
    if ( IS_NPC(ch) )
       return 50;
    if ( get_eq_char(ch, WEAR_WIELD) )
      ++penalty;
    if ( get_eq_char(ch, WEAR_DUAL_WIELD) )
      ++penalty;
    if ( get_eq_char(ch, WEAR_MISSILE_WIELD) )
      ++penalty;
    if ( get_eq_char(ch, WEAR_HOLD) )
      ++penalty;
    if ( get_eq_char(ch, WEAR_SHIELD) )
      ++penalty;
    return URANGE(5, (ch->top_level+15)/5 + get_curr_dex(ch)-13 - penalty, 20);
}



/*
 * Retrieve a character's carry capacity.
 */
int can_carry_w( CHAR_DATA *ch )
{
    if ( !IS_NPC(ch) && get_trust(ch) >= LEVEL_IMMORTAL )
	return 1000000;

    if ( IS_NPC(ch) && IS_SET(ch->act, ACT_PET) )
	return 0;

    return str_app[get_curr_str(ch)].carry;
}


/*
 * See if a player/mob can take a piece of prototype eq		-Thoric
 */
bool can_take_proto( CHAR_DATA *ch )
{
  if ( IS_IMMORTAL(ch) )
    return TRUE;
  else
  if ( IS_NPC(ch) && IS_SET(ch->act, ACT_PROTOTYPE) )
    return TRUE;
  else
    return FALSE;
}


/*
 * See if a string is one of the names of an object.
 */
bool is_name( const char *str, char *namelist )
{
    char name[MAX_INPUT_LENGTH];

    for ( ; ; )
    {
	namelist = one_argument( namelist, name );
	if ( name[0] == '\0' )
	    return FALSE;
	if ( !str_cmp( str, name ) )
	    return TRUE;
    }
}

bool is_name_prefix( const char *str, char *namelist )
{
    char name[MAX_INPUT_LENGTH];

    for ( ; ; )
    {
	namelist = one_argument( namelist, name );
	if ( name[0] == '\0' )
	    return FALSE;
	if ( !str_prefix( str, name ) )
	    return TRUE;
    }
}

/*
 * See if a string is one of the names of an object.		-Thoric
 * Treats a dash as a word delimiter as well as a space
 */
bool is_name2( const char *str, char *namelist )
{
    char name[MAX_INPUT_LENGTH];

    for ( ; ; )
    {
	namelist = one_argument2( namelist, name );
	if ( name[0] == '\0' )
	    return FALSE;
	if ( !str_cmp( str, name ) )
	    return TRUE;
    }
}

bool is_name2_prefix( const char *str, char *namelist )
{
    char name[MAX_INPUT_LENGTH];

    for ( ; ; )
    {
	namelist = one_argument2( namelist, name );
	if ( name[0] == '\0' )
	    return FALSE;
	if ( !str_prefix( str, name ) )
	    return TRUE;
    }
}

/*								-Thoric
 * Checks if str is a name in namelist supporting multiple keywords
 */
bool nifty_is_name( char *str, char *namelist )
{
    char name[MAX_INPUT_LENGTH];
    
    if ( !str || str[0] == '\0' )
      return FALSE;
 
    for ( ; ; )
    {
	str = one_argument2( str, name );
	if ( name[0] == '\0' )
	    return TRUE;
	if ( !is_name2( name, namelist ) )
	    return FALSE;
    }
}

bool nifty_is_name_prefix( char *str, char *namelist )
{
    char name[MAX_INPUT_LENGTH];
    
    if ( !str || str[0] == '\0' )
      return FALSE;
 
    for ( ; ; )
    {
	str = one_argument2( str, name );
	if ( name[0] == '\0' )
	    return TRUE;
	if ( !is_name2_prefix( name, namelist ) )
	    return FALSE;
    }
}

/*
 * Apply or remove an affect to a character.
 */
void affect_modify( CHAR_DATA *ch, AFFECT_DATA *paf, bool fAdd )
{
    OBJ_DATA *wield;
    int mod;
    struct skill_type *skill;
    ch_ret retcode;

    mod = paf->modifier;

    if ( fAdd )
    {
	SET_BIT( ch->affected_by, paf->bitvector );
    }
    else
    {
	REMOVE_BIT( ch->affected_by, paf->bitvector );
	/*
	 * might be an idea to have a duration removespell which returns
	 * the spell after the duration... but would have to store
	 * the removed spell's information somewhere...		-Thoric
	 */
	if ( (paf->location % REVERSE_APPLY) == APPLY_REMOVESPELL )
	  return;
	switch( paf->location % REVERSE_APPLY )
	{
	  case APPLY_AFFECT:        
               if( !IS_SET( race_table[ch->race]->affected, mod ) )
                   REMOVE_BIT( ch->affected_by, mod );	
               return;
	  case APPLY_RESISTANT:  
               if( !IS_SET( race_table[ch->race]->resist, mod ) )
                   REMOVE_BIT( ch->resistant, mod );	
              return;
	  case APPLY_IMMUNE:
               if( !IS_SET( race_table[ch->race]->immune, mod ) )
                   REMOVE_BIT( ch->immune, mod );
               return;
	  case APPLY_SUSCEPTIBLE:   
               if( !IS_SET( race_table[ch->race]->suscept, mod ) )
                   REMOVE_BIT( ch->susceptible, mod );
              return;
	  case APPLY_WEARSPELL:	    /* affect only on wear */		return;
	  case APPLY_REMOVE:	    SET_BIT( ch->affected_by, mod );	return;
          case APPLY_ITEM_SKILL:    
              if( IS_NPC(ch)) 
                  return;
              ch->pcdata->item_skill[mod] = UMAX(0, ch->pcdata->item_skill[mod]-1); 
              if( skill_table[mod]->type == SKILL_TONGUE && ch->pcdata->item_skill[mod] == 0 
              && !knows_language(ch, ch->speaking, ch )  )
              {
                 if( ch->race != RACE_WOOKIEE ) 
                     do_speak(ch, "basic"); 
                 else
                     do_speak(ch, "shyriiwook");
              }
              return;
	}
	mod = 0 - mod;
    }

    switch ( paf->location % REVERSE_APPLY )
    {
    default:
	bug( "Affect_modify: unknown location %d.", paf->location );
	return;

    case APPLY_NONE:						break;
    case APPLY_WEIGHT:	                                        break;   
/* Doesn't work properly.
 * -Lajos
                              ch->carry_weight		+= mod; break;
 */
    case APPLY_STR:           ch->mod_str		+= mod;	break;
    case APPLY_DEX:           ch->mod_dex		+= mod;	break;
    case APPLY_INT:           ch->mod_int		+= mod;	break;
    case APPLY_WIS:           ch->mod_wis		+= mod;	break;
    case APPLY_CON:	      ch->mod_con		+= mod;	break;
    case APPLY_CHA:	      ch->mod_cha		+= mod; break;
    case APPLY_LCK:	      ch->mod_lck		+= mod; break;
    case APPLY_MAGIC_RESISTANCE: ch->magic_resistance	+= mod; break;
    case APPLY_DAMAGE_RESISTANCE: ch->damage_resistance	+= mod; break;
    case APPLY_SEX:
	ch->sex = (ch->sex+mod) % 3;
	if ( ch->sex < 0 )
	  ch->sex += 2;
	ch->sex = URANGE( 0, ch->sex, 2 );
	break;
    case APPLY_LEVEL:						break;
    case APPLY_AGE:	      ch->pcdata->age_mod	+= mod;	break;
    case APPLY_HEIGHT:	      ch->height		+= mod;	break;
    case APPLY_MANA:          ch->max_mana		+= mod;	break;
    case APPLY_HIT:           ch->max_hit		+= mod;	break;
    case APPLY_SNIPERWEAPON:  ch->sniperweapon		+= mod;	break;
    case APPLY_MOVE:          ch->max_move		+= mod;	break;
    case APPLY_GOLD:						break;
    case APPLY_EXP:						break;
    case APPLY_ATTACK_SPEED:						break;
    case APPLY_AC:            ch->armor			+= mod;	break;
    case APPLY_NUM_ATTACKS:            ch->bonus_attacks		+= mod;	break;
    case APPLY_HITROLL:       ch->hitroll		+= mod;	break;
    case APPLY_DAMROLL:       ch->damroll		+= mod;	break;
    case APPLY_SAVING_POISON: ch->saving_poison_death	+= mod;	break;
    case APPLY_SAVING_ROD:    ch->saving_wand		+= mod;	break;
    case APPLY_SAVING_PARA:   ch->saving_para_petri	+= mod;	break;
    case APPLY_SAVING_BREATH: ch->saving_breath		+= mod;	break;
    case APPLY_SAVING_SPELL:  ch->saving_spell_staff	+= mod;	break;
    case APPLY_AFFECT:        SET_BIT( ch->affected_by, mod );	break;
    case APPLY_RESISTANT:     SET_BIT( ch->resistant, mod );	break;
    case APPLY_IMMUNE:        SET_BIT( ch->immune, mod );	break;
    case APPLY_SUSCEPTIBLE:   SET_BIT( ch->susceptible, mod );	break;
    case APPLY_WEAPONSPELL:	/* see fight.c */		break;
    case APPLY_REMOVE:	      REMOVE_BIT(ch->affected_by, mod);	break;
    case APPLY_ITEM_SKILL: 
        if( !IS_NPC(ch)) 
            ch->pcdata->item_skill[mod] += 1; 
        break;
    case APPLY_FULL:
	if ( !IS_NPC(ch) )
        {
            ch->pcdata->min_condition[COND_FULL] = URANGE( 0, ch->pcdata->min_condition[COND_FULL] + mod, MAX_COND_VAL );
            ch->pcdata->condition[COND_FULL]     = URANGE( 0, ch->pcdata->condition[COND_FULL] + mod, MAX_COND_VAL );
            ch->pcdata->condition[COND_FULL]     = URANGE( ch->pcdata->condition[COND_FULL], ch->pcdata->min_condition[COND_FULL], MAX_COND_VAL );
        }
	break;

    case APPLY_THIRST:
	if ( !IS_NPC(ch) )
        {
            ch->pcdata->min_condition[COND_THIRST] = URANGE( 0, ch->pcdata->min_condition[COND_THIRST] + mod, MAX_COND_VAL );
            ch->pcdata->condition[COND_THIRST]     = URANGE( 0, ch->pcdata->condition[COND_THIRST] + mod, MAX_COND_VAL );
            ch->pcdata->condition[COND_THIRST]     = URANGE( ch->pcdata->condition[COND_THIRST], ch->pcdata->min_condition[COND_THIRST], MAX_COND_VAL );
        }
	break;

    case APPLY_DRUNK:
	if ( !IS_NPC(ch) )
        {
            ch->pcdata->min_condition[COND_DRUNK] = URANGE( 0, ch->pcdata->min_condition[COND_DRUNK] + mod, MAX_DRUNK_VAL );
            ch->pcdata->condition[COND_DRUNK]     = URANGE( 0, ch->pcdata->condition[COND_DRUNK] + mod, MAX_DRUNK_VAL );
            ch->pcdata->condition[COND_DRUNK]     = URANGE( ch->pcdata->condition[COND_DRUNK], ch->pcdata->min_condition[COND_DRUNK], MAX_DRUNK_VAL );
        }
	break;

    case APPLY_MENTALSTATE:
	ch->mental_state	= URANGE(-100, ch->mental_state + mod, 100);
	break;
    case APPLY_EMOTION:
	ch->emotional_state	= URANGE(-100, ch->emotional_state + mod, 100);
	break;

    case APPLY_STRIPSN:
	if ( IS_VALID_SN(mod) )
	  affect_strip( ch, mod );
	else
	  bug( "affect_modify: APPLY_STRIPSN invalid sn %d", mod );
	break;

/* spell cast upon wear/removal of an object	-Thoric */
    case APPLY_WEARSPELL:
    case APPLY_REMOVESPELL:
        if( !ch->in_room )
        {
            bug("Wear/removespell triggered in a null room by %s", ch->name);
            return;
        }
	if ( IS_SET(ch->in_room->room_flags, ROOM_NO_MAGIC)
	||   IS_SET(ch->immune, RIS_MAGIC)
	||   saving_char == ch		/* so save/quit doesn't trigger */
	||   loading_char == ch )	/* so loading doesn't trigger */
	   return;

	mod = abs(mod);
	if ( IS_VALID_SN(mod)
	&&  (skill=skill_table[mod]) != NULL
	&&   skill->type == SKILL_SPELL )
	   if ( (retcode=(*skill->spell_fun) ( mod, ch->skill_level[FORCE_ABILITY], ch, ch )) == rCHAR_DIED
	   ||   char_died(ch) )
	      return;
	break;


/* skill apply types	-Thoric */

    case APPLY_PALM:
        if( !IS_NPC(ch) )
          ch->pcdata->item_bonus[gsn_palm] += mod;
        break;
    case APPLY_TRACK:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_track] += mod;
	break;
    case APPLY_HIDE:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_hide] += mod;
	break;
    case APPLY_STEAL:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_steal] += mod;
	break;
    case APPLY_SNEAK:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_sneak] += mod;
	break;
    case APPLY_PICK:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_pick_lock] += mod;
	break;
    case APPLY_BACKSTAB:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_backstab] += mod;
	break;
    case APPLY_DETRAP:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_detrap] += mod;
	break;
    case APPLY_DODGE:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_dodge] += mod;
	break;
    case APPLY_PEEK:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_peek] += mod;
	break;
    case APPLY_SCAN:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_scan] += mod;
	break;
    case APPLY_GOUGE:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_gouge] += mod;
	break;
    case APPLY_SEARCH:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_search] += mod;
	break;
    case APPLY_DIG:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_dig] += mod;
	break;
    case APPLY_MOUNT:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_mount] += mod;
	break;
    case APPLY_DISARM:
	if ( !IS_NPC(ch)  )
	  ch->pcdata->item_bonus[gsn_disarm] += mod;
	break;
    case APPLY_NEGOTIATE:
        if ( !IS_NPC(ch) )
          ch->pcdata->item_bonus[gsn_negotiate] += mod;
        break;
    case APPLY_KICK:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_kick] += mod;
	break;
    case APPLY_PARRY:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_parry] += mod;
	break;
    case APPLY_BASH:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_bash] += mod;
	break;
    case APPLY_STUN:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_stun] += mod;
	break;
    case APPLY_PUNCH:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_punch] += mod;
	break;
    case APPLY_CLIMB:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_climb] += mod;
	break;
    case APPLY_GRIP:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_grip] += mod;
	break;
    case APPLY_VIBRO:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_vibro_blades] += mod;
	break;
    case APPLY_BLASTERS:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_blasters] += mod;
	break;
    case APPLY_SWORDS:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_swords] += mod;
	break;
    case APPLY_LIGHTSABERS:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_lightsabers] += mod;
	break;
    case APPLY_UNARMED:
	if ( !IS_NPC(ch) )
	  ch->pcdata->item_bonus[gsn_unarmed] += mod;
	break;
    case APPLY_WHIPS:
       if ( !IS_NPC(ch ) )
          ch->pcdata->item_bonus[gsn_whip] += mod;
       break;
    case APPLY_BLUDGEONS:
       if ( !IS_NPC(ch) )
          ch->pcdata->item_bonus[gsn_bludgeons] += mod;
       break;
    case APPLY_AXES:
       if( !IS_NPC(ch) )
          ch->pcdata->item_bonus[gsn_vibroaxes] += mod;
       break;
    case APPLY_FLAMETHROWERS:
       if( !IS_NPC(ch) )
          ch->pcdata->item_bonus[gsn_flamethrowers] += mod;
       break;
    case APPLY_BOWCASTERS:
       if( !IS_NPC(ch) )
          ch->pcdata->item_bonus[gsn_bowcasters] += mod;
       break;
    case APPLY_SLUGTHROWERS:
       if( !IS_NPC(ch) )
          ch->pcdata->item_bonus[gsn_slugthrowers] += mod;
       break;
    case APPLY_FORCEPIKES:
       if( !IS_NPC(ch) )
          ch->pcdata->item_bonus[gsn_force_pikes] += mod;
       break;
    case APPLY_PICKSHIPLOCK:
       if( !IS_NPC(ch) )
          ch->pcdata->item_bonus[gsn_pickshiplock] += mod;
       break;
    case APPLY_BREW:
       if( !IS_NPC(ch) )
          ch->pcdata->item_bonus[gsn_brew] += mod;
       break;
    case APPLY_EVADE:
       if( !IS_NPC(ch) )
          ch->pcdata->item_bonus[gsn_evade] += mod;
       break;
    case APPLY_TUCK:
       if( !IS_NPC(ch) )
          ch->pcdata->item_bonus[gsn_tuck] += mod;
       break;
    }

    /*
     * Check for weapon wielding.
     * Guard against recursion (for weapons with affects).
     */
    if ( !IS_NPC( ch )
    &&   saving_char != ch
    && ( wield = get_eq_char( ch, WEAR_WIELD ) ) != NULL
    &&   get_obj_weight(wield) > str_app[get_curr_str(ch)].wield )
    {
	static int depth;

	if ( depth == 0 )
	{
	    depth++;
	    act( AT_ACTION, "You are too weak to wield $p any longer.", 
		ch, wield, NULL, TO_CHAR );
	    act( AT_ACTION, "$n stops wielding $p.", ch, wield, NULL, TO_ROOM );
	    unequip_char( ch, wield );
	    depth--;
	}
    }

    return;
}



/*
 * Give an affect to a char.
 */
void affect_to_char( CHAR_DATA *ch, AFFECT_DATA *paf )
{
    AFFECT_DATA *paf_new;

    if ( !ch )
    {
      bug( "Affect_to_char: NULL ch!", 0 );
      return;
    }

    if ( !paf )
    {
      bug( "Affect_to_char: NULL paf!", 0 );
      return;
    }

    CREATE( paf_new, AFFECT_DATA, 1 );
    LINK( paf_new, ch->first_affect, ch->last_affect, next, prev );
    paf_new->type	= paf->type;
    paf_new->duration	= paf->duration;
    paf_new->location	= paf->location;
    paf_new->modifier	= paf->modifier;
    paf_new->bitvector	= paf->bitvector;

    affect_modify( ch, paf_new, TRUE );
    return;
}


/*
 * Remove an affect from a char.
 */
void affect_remove( CHAR_DATA *ch, AFFECT_DATA *paf )
{
    if ( !ch->first_affect )
    {
	bug( "Affect_remove: no affect.", 0 );
	return;
    }

    affect_modify( ch, paf, FALSE );

    UNLINK( paf, ch->first_affect, ch->last_affect, next, prev );
    DISPOSE( paf );
    return;
}

/*
 * Strip all affects of a given sn.
 */
void affect_strip( CHAR_DATA *ch, int sn )
{
    AFFECT_DATA *paf;
    AFFECT_DATA *paf_next;

    for ( paf = ch->first_affect; paf; paf = paf_next )
    {
	paf_next = paf->next;
	if ( paf->type == sn )
	    affect_remove( ch, paf );
    }

    return;
}



/*
 * Return true if a char is affected by a spell.
 */
bool is_affected( CHAR_DATA *ch, int sn )
{
    AFFECT_DATA *paf;

    for ( paf = ch->first_affect; paf; paf = paf->next )
	if ( paf->type == sn )
	    return TRUE;

    return FALSE;
}


/*
 * Add or enhance an affect.
 * Limitations put in place by Thoric, they may be high... but at least
 * they're there :)
 */
void affect_join( CHAR_DATA *ch, AFFECT_DATA *paf )
{
    AFFECT_DATA *paf_old;

    for ( paf_old = ch->first_affect; paf_old; paf_old = paf_old->next )
	if ( paf_old->type == paf->type )
	{
	    paf->duration = UMIN( 1000000, paf->duration + paf_old->duration );
	    if ( paf->modifier )
		paf->modifier = UMIN( 5000, paf->modifier + paf_old->modifier );
	    else
	        paf->modifier = paf_old->modifier;
	    affect_remove( ch, paf_old );
	    break;
	}

    affect_to_char( ch, paf );
    return;
}


/*
 * Move a char out of a room.
 */
void char_from_room( CHAR_DATA *ch )
{
    OBJ_DATA *obj;

    if ( !ch )
    {
	bug( "Char_from_room: NULL char.", 0 );
	return;
    }

    if ( !ch->in_room )
    {
	bug( "Char_from_room: NULL room: %s", ch->name );
	return;
    }

    if( ch->watching )
       stop_watching( ch );

    if ( !IS_NPC(ch) )
    {
 	--ch->in_room->area->nplayer;
        if( ch->in_room->area->nplayer < 0 )
           ch->in_room->area->nplayer = 0;
    }

    if ( ( obj = get_eq_char( ch, WEAR_LIGHT ) ) != NULL
    &&   obj->item_type == ITEM_LIGHT
    &&   obj->value[2] != 0
    &&   ch->in_room->light > 0 )
	--ch->in_room->light;

    UNLINK( ch, ch->in_room->first_person, ch->in_room->last_person,
		next_in_room, prev_in_room );
    ch->was_in_room  = ch->in_room;
    ch->in_room      = NULL;
    ch->next_in_room = NULL;
    ch->prev_in_room = NULL;

    if ( !IS_NPC(ch)
    &&   get_timer( ch, TIMER_SHOVEDRAG ) > 0 )
	remove_timer( ch, TIMER_SHOVEDRAG );

    return;
}


/*
 * Move a char into a room.
 */
void char_to_room( CHAR_DATA *ch, ROOM_INDEX_DATA *pRoomIndex )
{
    OBJ_DATA *obj;

    if ( !ch )
    {
	bug( "Char_to_room: NULL ch!", 0 );
	return;
    }
    if ( ch->in_room && ch->in_room != pRoomIndex)
    {
        bug( "Char_to_room: %s is in a room already, unlinking.", ch->name );
        char_from_room( ch );
    }
    if ( !pRoomIndex )
    {
	char buf[MAX_STRING_LENGTH];

	sprintf( buf, "Char_to_room: %s -> NULL room!  Putting char in limbo (%d)",
		ch->name, ROOM_VNUM_LIMBO );
	bug( buf, 0 );
        /* This used to just return, but there was a problem with crashing
           and I saw no reason not to just put the char in limbo. -Narn */
        pRoomIndex = get_room_index( ROOM_VNUM_LIMBO );
    }

    ch->in_room		= pRoomIndex;
    LINK( ch, pRoomIndex->first_person, pRoomIndex->last_person,
    	      next_in_room, prev_in_room );

    if ( !IS_NPC(ch) )
    {
      if( ch->in_room->area->nplayer < 0 )
          ch->in_room->area->nplayer = 0;
      if ( ++ch->in_room->area->nplayer > ch->in_room->area->max_players )
	ch->in_room->area->max_players = ch->in_room->area->nplayer;
    }
    if ( ( obj = get_eq_char( ch, WEAR_LIGHT ) ) != NULL
    &&   obj->item_type == ITEM_LIGHT
    &&   obj->value[2] != 0 )
	++ch->in_room->light;

    if ( !IS_NPC(ch)
    &&    IS_SET(ch->in_room->room_flags, ROOM_SAFE)
    &&    get_timer(ch, TIMER_SHOVEDRAG) <= 0 )
       add_timer( ch, TIMER_SHOVEDRAG, 10, NULL, 0 );  /*-30 Seconds-*/

    /*
     * Delayed Teleport rooms					-Thoric
     * Should be the last thing checked in this function
     */
    if ( IS_SET( ch->in_room->room_flags, ROOM_TELEPORT )
    &&	 ch->in_room->tele_delay > 0 )
    {
	TELEPORT_DATA *tele;

	for ( tele = first_teleport; tele; tele = tele->next )
	  if ( tele->room == pRoomIndex )
	    return;

	CREATE( tele, TELEPORT_DATA, 1 );
	LINK( tele, first_teleport, last_teleport, next, prev );
	tele->room		= pRoomIndex;
	tele->timer		= pRoomIndex->tele_delay;
    }
    if( !ch->was_in_room )
      ch->was_in_room = ch->in_room;
    return;
}

/*
 * Give an obj to a char.
 */
OBJ_DATA *obj_to_char( OBJ_DATA *obj, CHAR_DATA *ch )
{
    OBJ_DATA *otmp;
    OBJ_DATA *oret = obj;
    bool skipgroup, grouped;
    int oweight = get_obj_weight( obj );
    int onum = get_obj_number( obj );
    int wear_loc = obj->wear_loc;

    skipgroup = FALSE;
    grouped = FALSE;

    if (IS_OBJ_STAT( obj, ITEM_PROTOTYPE ) )
    {
	if (!IS_IMMORTAL( ch ) 
	&& (IS_NPC(ch) && !IS_SET(ch->act, ACT_PROTOTYPE)) )
	  return obj_to_room( obj, ch->in_room );
    }

    if ( loading_char == ch )
    {
	int x,y;
	for ( x = 0; x < MAX_WEAR; x++ )
	  for ( y = 0; y < MAX_LAYERS; y++ )
	    if ( save_equipment[x][y] == obj )
	    {
		skipgroup = TRUE;
		break;
	    }
    }

    if( !IS_NPC(ch) && !IS_IMMORTAL(ch) && IS_SET( obj->extra_flags, ITEM_INVENTORY ) )
        REMOVE_BIT( obj->extra_flags, ITEM_INVENTORY );         
    /* Do not stack armed explosives! */
    if( (obj->item_type == ITEM_GRENADE || obj->item_type == ITEM_LANDMINE)
    &&  obj->value[5] == 1 )
       skipgroup = TRUE;

    if ( !skipgroup )
      for ( otmp = ch->first_carrying; otmp; otmp = otmp->next_content )
	if ( (oret=group_object( otmp, obj )) == otmp )
	{
	    grouped = TRUE;
	    break;
	}

    if ( !grouped )
    {
	LINK( obj, ch->first_carrying, ch->last_carrying, next_content, prev_content );
	obj->carried_by	 		= ch;
	obj->in_room	 		= NULL;
	obj->in_obj	 		= NULL;
    }
    if (wear_loc == WEAR_NONE)
    {
	ch->carry_number	+= onum;
	ch->carry_weight	+= oweight;
    }
    else
        ch->carry_weight        += oweight;
/*
    else
    if ( !IS_SET(extra_flags, ITEM_MAGIC) )
	ch->carry_weight	+= oweight;
 * -Old code makes magical items weightless when worn, weird.
 * -Lajos
 */
    /* Stolen Item Check
     * -Lajos
     */
    if( obj->stolen_from && obj->stolen_from == ch )
    {
       obj->stolen_from = NULL;
       if( IS_OBJ_STAT( obj, ITEM_STOLEN ) )
           REMOVE_BIT( obj->extra_flags, ITEM_STOLEN );
    }

    return (oret ? oret : obj);
}



/*
 * Take an obj from its character.
 */
void obj_from_char( OBJ_DATA *obj )
{
    CHAR_DATA *ch;

    if ( ( ch = obj->carried_by ) == NULL )
    {
	bug( "Obj_from_char: null ch.", 0 );
	return;
    }

    if ( obj->wear_loc != WEAR_NONE )
	unequip_char( ch, obj );

    /* obj may drop during unequip... */
    if ( !obj->carried_by )
      return;

    UNLINK( obj, ch->first_carrying, ch->last_carrying, next_content, prev_content );

    if ( IS_OBJ_STAT( obj, ITEM_COVERING ) && obj->first_content )
	empty_obj( obj, NULL, NULL );

    obj->in_room	 = NULL;
    obj->carried_by	 = NULL;
    ch->carry_number	-= get_obj_number( obj );
    ch->carry_weight	-= get_obj_weight( obj );
    return;
}


/*
 * Find the ac value of an obj, including position effect.
 */
int apply_ac( OBJ_DATA *obj, int iWear )
{
    if ( obj->item_type != ITEM_ARMOR && obj->item_type != ITEM_CARMOR)
	return 0;

    switch ( iWear )
    {
    case WEAR_BODY:	return 3 * obj->value[0];
    case WEAR_HEAD:	return 2 * obj->value[0];
    case WEAR_LEGS:	return 2 * obj->value[0];
    case WEAR_FEET:	return     obj->value[0];
    case WEAR_HANDS:	return     obj->value[0];
    case WEAR_ARMS:	return     obj->value[0];
    case WEAR_SHIELD:	return     obj->value[0];
    case WEAR_FINGER_L:	return     obj->value[0];
    case WEAR_FINGER_R: return     obj->value[0];
    case WEAR_NECK_1:	return     obj->value[0];
    case WEAR_NECK_2:	return     obj->value[0];
    case WEAR_ABOUT:	return 2 * obj->value[0];
    case WEAR_WAIST:	return     obj->value[0];
    case WEAR_WRIST_L:	return     obj->value[0];
    case WEAR_WRIST_R:	return     obj->value[0];
    case WEAR_HOLD:	return     obj->value[0];
    case WEAR_EYES:	return	   obj->value[0];
    case WEAR_TRINKET:  return	   obj->value[0];
    case WEAR_DATAJACK: return     0;
    }

    return 0;
}



/*
 * Find a piece of eq on a character.
 * Will pick the top layer if clothing is layered.		-Thoric
 */
OBJ_DATA *get_eq_char( CHAR_DATA *ch, int iWear )
{
    OBJ_DATA *obj, *maxobj = NULL;

    for ( obj = ch->first_carrying; obj; obj = obj->next_content )
	if ( obj->wear_loc == iWear )
	{
	    if ( !obj->layers )
		return obj;
	    else
	    if ( !maxobj
	    ||    obj->layers > maxobj->layers )
		maxobj = obj;
	}
    return maxobj;
}



/*
 * Equip a char with an obj.
 */
void equip_char( CHAR_DATA *ch, OBJ_DATA *obj, int iWear )
{
    AFFECT_DATA *paf;
    OBJ_DATA	*otmp;

    if ( (otmp=get_eq_char( ch, iWear )) != NULL
    &&   (!otmp->layers || !obj->layers) )
    {
	bug( "Equip_char: already equipped (%d).", iWear );
	return;
    }

    separate_obj(obj);	/* just in case */
    if ( ( IS_OBJ_STAT(obj, ITEM_ANTI_EVIL)    && IS_EVIL(ch)    )
    ||   ( IS_OBJ_STAT(obj, ITEM_ANTI_GOOD)    && IS_GOOD(ch)    )
    ||   ( IS_OBJ_STAT(obj, ITEM_ANTI_NEUTRAL) && IS_NEUTRAL(ch) ) )
    {
	/*
	 * Thanks to Morgenes for the bug fix here!
	 */
	if ( loading_char != ch )
	{
	   act( AT_MAGIC, "You are zapped by $p and drop it.", ch, obj, NULL, TO_CHAR );
	   act( AT_MAGIC, "$n is zapped by $p and drops it.",  ch, obj, NULL, TO_ROOM );
	}
	if ( obj->carried_by )
	   obj_from_char( obj );
	obj_to_room( obj, ch->in_room );
	oprog_zap_trigger( ch, obj);
	if ( IS_SET(sysdata.save_flags, SV_ZAPDROP) && !char_died(ch) )
	    save_char_obj( ch );
	return;
    }

    ch->armor      	-= apply_ac( obj, iWear );
    obj->wear_loc	 = iWear;

    ch->carry_number	-= get_obj_number( obj );
    /* Cut it out with the weightless magic items already. 
     * -Lajos
    if ( IS_SET( obj->extra_flags, ITEM_MAGIC ) )
      ch->carry_weight  -= get_obj_weight( obj );
     */
    for ( paf = obj->pIndexData->first_affect; paf; paf = paf->next )
	affect_modify( ch, paf, TRUE );
    for ( paf = obj->first_affect; paf; paf = paf->next )
	affect_modify( ch, paf, TRUE );

    if ( obj->item_type == ITEM_LIGHT
    &&   obj->value[2] != 0
    &&   ch->in_room )
	++ch->in_room->light;

    return;
}



/*
 * Unequip a char with an obj.
 */
void unequip_char( CHAR_DATA *ch, OBJ_DATA *obj )
{
    AFFECT_DATA *paf;

    if ( obj->wear_loc == WEAR_NONE )
    {
	bug( "Unequip_char: already unequipped.", 0 );
	return;
    }

    ch->carry_number	+= get_obj_number( obj );
    /* Enough with the magical items without weights while worn junk.
     * -Lajos
    if ( IS_SET( obj->extra_flags, ITEM_MAGIC ) )
      ch->carry_weight  += get_obj_weight( obj );
     */
    ch->armor		+= apply_ac( obj, obj->wear_loc );
    obj->wear_loc	 = -1;

    for ( paf = obj->pIndexData->first_affect; paf; paf = paf->next )
	affect_modify( ch, paf, FALSE );
    if ( obj->carried_by )
      for ( paf = obj->first_affect; paf; paf = paf->next )
	affect_modify( ch, paf, FALSE );

    if ( !obj->carried_by )
      return;

    if ( obj->item_type == ITEM_LIGHT
    &&   obj->value[2] != 0
    &&   ch->in_room
    &&   ch->in_room->light > 0 )
	--ch->in_room->light;

    return;
}



/*
 * Count occurrences of an obj in a list.
 */
int count_obj_list( OBJ_INDEX_DATA *pObjIndex, OBJ_DATA *list )
{
    OBJ_DATA *obj;
    int nMatch;

    nMatch = 0;
    for ( obj = list; obj; obj = obj->next_content )
	if ( obj->pIndexData == pObjIndex )
	    nMatch++;

    return nMatch;
}



/*
 * Move an obj out of a room.
 */
void	write_corpses	args( ( CHAR_DATA *ch, char *name ) );

int falling;

void obj_from_room( OBJ_DATA *obj )
{
    ROOM_INDEX_DATA *in_room;

    if ( ( in_room = obj->in_room ) == NULL )
    {
	bug( "obj_from_room: NULL.", 0 );
	return;
    }

    UNLINK( obj, in_room->first_content, in_room->last_content,
    		 next_content, prev_content );

    if ( IS_OBJ_STAT( obj, ITEM_COVERING ) && obj->first_content )
	empty_obj( obj, NULL, obj->in_room );

    if (obj->item_type == ITEM_FIRE)
	  obj->in_room->light -= obj->count;

    obj->carried_by   = NULL;
    obj->in_obj	      = NULL;
    obj->in_room      = NULL;
    if ( obj->pIndexData->vnum == OBJ_VNUM_CORPSE_PC && falling == 0 )
      write_corpses( NULL, obj->short_descr+14 );
    return;
}


/*
 * Move an obj into a room.
 */
OBJ_DATA *obj_to_room( OBJ_DATA *obj, ROOM_INDEX_DATA *pRoomIndex )
{
    OBJ_DATA *otmp, *oret;
    sh_int count = obj->count;
    sh_int item_type = obj->item_type;
    if( !((item_type == ITEM_GRENADE || item_type == ITEM_LANDMINE)
    && obj->value[5] == 1 )) /* live device DO NOT GROUP */    
       for ( otmp = pRoomIndex->first_content; otmp; otmp = otmp->next_content )
  	  if ( (oret=group_object( otmp, obj )) == otmp )
	  {
	     if (item_type == ITEM_FIRE)
	        pRoomIndex->light += count;
	     return oret;
	  }

    LINK( obj, pRoomIndex->first_content, pRoomIndex->last_content,
    	       next_content, prev_content );
    obj->in_room				= pRoomIndex;
    obj->carried_by				= NULL;
    obj->in_obj					= NULL;
    if (item_type == ITEM_FIRE)
      pRoomIndex->light += count;
    falling++;
    obj_fall( obj, FALSE );
    falling--;
    if ( obj->pIndexData->vnum == OBJ_VNUM_CORPSE_PC && falling == 0 )
      write_corpses( NULL, obj->short_descr+14 );
    return obj;
}



/*
 * Move an object into an object.
 */
OBJ_DATA *obj_to_obj( OBJ_DATA *obj, OBJ_DATA *obj_to )
{
    OBJ_DATA *otmp, *oret;

    if ( obj == obj_to )
    {
	bug( "Obj_to_obj: trying to put object inside itself: vnum %d", obj->pIndexData->vnum );
	return obj;
    }
    /* Big carry_weight bug fix here by Thoric */
    if ( obj->carried_by != obj_to->carried_by )
    {
       if ( obj->carried_by )
	 obj->carried_by->carry_weight -= get_obj_weight( obj );
       if ( obj_to->carried_by )
	 obj_to->carried_by->carry_weight += get_obj_weight( obj );
    }

    if( !((obj->item_type == ITEM_GRENADE || obj->item_type == ITEM_LANDMINE)
        && obj->value[5] == 1 )) /*Live device do NOT group */ 
    for ( otmp = obj_to->first_content; otmp; otmp = otmp->next_content )
	if ( (oret=group_object( otmp, obj )) == otmp )
	    return oret;

    LINK( obj, obj_to->first_content, obj_to->last_content,
    	       next_content, prev_content );
    obj->in_obj				 = obj_to;
    obj->in_room			 = NULL;
    obj->carried_by			 = NULL;

    return obj;
}


/*
 * Move an object out of an object.
 */
void obj_from_obj( OBJ_DATA *obj )
{
    OBJ_DATA *obj_from;

    if ( ( obj_from = obj->in_obj ) == NULL )
    {
	bug( "Obj_from_obj: null obj_from.", 0 );
	return;
    }

    if( obj_from->first_content == NULL || obj_from->last_content == NULL )
    {
       bug( "Obj_from_obj: improperly nested object, corrected to obj->in_obj = NULL; Potential fatal error, obj_from content list is broken.", 0 );
       obj->in_obj = NULL;
       return;
    }

    UNLINK( obj, obj_from->first_content, obj_from->last_content,
    		 next_content, prev_content );

    if( obj_from->pIndexData->vnum == OBJ_VNUM_CORPSE_PC )
       write_corpses( NULL, obj_from->short_descr+14);

    if ( IS_OBJ_STAT( obj, ITEM_COVERING ) && obj->first_content )
	empty_obj( obj, obj->in_obj, NULL );

    obj->in_obj       = NULL;
    obj->in_room      = NULL;
    obj->carried_by   = NULL;

    for ( ; obj_from; obj_from = obj_from->in_obj )
	if ( obj_from->carried_by )
	    obj_from->carried_by->carry_weight -= get_obj_weight( obj );
    return;
}



/*
 * Extract an obj from the world.
 */
void extract_obj( OBJ_DATA *obj )
{
    OBJ_DATA *obj_content;
    OBJ_DATA *next_content;

    if ( !obj || obj == NULL )
    {
	bug( "extract_obj: !obj" );
	return;
    }

    if ( obj_extracted(obj) )
    {
	bug( "extract_obj: obj %d already extracted!", obj->pIndexData->vnum );
	return;
    }

    if ( obj->item_type == ITEM_PORTAL )
      remove_portal( obj );

    if( auction->item == obj )   
    {
       talk_auction( "&Y&CAuction has been stopped due to object extraction." );
       if( auction->buyer != NULL && auction->buyer != auction->seller )
       {
          send_to_char( "Your money has been returned.\n\r", auction->buyer );
          auction->buyer->gold += auction->bet;
       }
       if( auction->seller != NULL )
       {
          auction->seller->gold += auction->deposit;
          send_to_char( "Your deposit has been returned.\n\r", auction->seller );
       }
       auction->item = NULL;
       auction->cur_auction = FALSE;
       return;
    }
    if ( obj->carried_by )
	obj_from_char( obj );
    else
    if ( obj->in_room )
	obj_from_room( obj );
    else
    if ( obj->in_obj )
	obj_from_obj( obj );

    if( obj->detonator )
    {
       obj->detonator->value[5]--;
       UNLINK( obj, obj->detonator->first_triggered, obj->detonator->last_triggered, next_triggered, prev_triggered );
       obj->detonator = NULL;
    }
    if( obj->first_triggered )
    {
       for( obj_content = obj->first_triggered; obj_content; obj_content = next_content )
       {
          next_content = obj_content->next_triggered;
          UNLINK( obj_content, obj->first_triggered, obj->last_triggered, next_triggered, prev_triggered );
          if( !IS_SET( obj_content->value[4], TRIGGER_TIMED ) && !IS_SET( obj_content->value[4], TRIGGER_PROXIMITY ) )
          { 
             obj_content->value[5] = 0;
             if( obj_content->armed_by )
             {
                STRFREE( obj_content->armed_by );
                obj_content->armed_by = NULL;
             }
          } 
          obj_content->detonator = NULL;
       }
    }
    if( obj->first_content )
    {
       for( obj_content = obj->first_content; obj_content != NULL; obj_content = next_content )
       {
           next_content = obj_content->next_content;
           if( !obj_extracted( obj_content) )
               extract_obj( obj_content );
       }
    }

    {
	AFFECT_DATA *paf;
	AFFECT_DATA *paf_next;

	for ( paf = obj->first_affect; paf; paf = paf_next )
	{
	    paf_next    = paf->next;
	    DISPOSE( paf );
	}
	obj->first_affect = obj->last_affect = NULL;
    }
    
    {
	EXTRA_DESCR_DATA *ed;
	EXTRA_DESCR_DATA *ed_next;

	for ( ed = obj->first_extradesc; ed; ed = ed_next )
	{
	    ed_next = ed->next;
	    STRFREE( ed->description );
	    STRFREE( ed->keyword     );
	    DISPOSE( ed );
	}
	obj->first_extradesc = obj->last_extradesc = NULL;
    }

    if ( obj == gobj_prev )
      gobj_prev		= obj->prev;

    UNLINK( obj, first_object, last_object, next, prev );
    /* shove onto extraction queue */
    queue_extracted_obj( obj );

    obj->pIndexData->count -= obj->count;
    numobjsloaded -= obj->count;
    --physicalobjects;
    if ( obj->serial == cur_obj )
    {
	cur_obj_extracted = TRUE;
	if ( global_objcode == rNONE )
	  global_objcode = rOBJ_EXTRACTED;
    }
    return;
}



/*
 * Extract a char from the world.
 */
void extract_char( CHAR_DATA *ch, bool fPull )
{
    CHAR_DATA *wch;
    OBJ_DATA *obj;
    char buf[MAX_STRING_LENGTH];
    ROOM_INDEX_DATA *location;

    if ( !ch )
    {
    	bug( "Extract_char: NULL ch.", 0 );
	return;		/* who removed this line? */
    }

    if ( !ch->in_room )
    {
	bug( "Extract_char: NULL room.", 0 );
	return;
    }

    if ( ch == supermob )
    {
	bug( "Extract_char: ch == supermob!", 0 );
	return;
    }

    if ( char_died(ch) )
    {
	sprintf( buf, "extract_char: %s already died!", ch->name );
	bug( buf, 0 );
	return;
    }

    if ( ch == cur_char )
      cur_char_died = TRUE;
    /* shove onto extraction queue */
    queue_extracted_char( ch, fPull );

    if ( gch_prev == ch )
      gch_prev = ch->prev;

    if ( fPull && !IS_SET(ch->act, ACT_POLYMORPHED))
	die_follower( ch );

    stop_fighting( ch, TRUE );

    if ( ch->mount )
    {
	REMOVE_BIT( ch->mount->act, ACT_MOUNTED );
	ch->mount = NULL;
	ch->position = POS_STANDING;
    }

    if ( IS_NPC(ch) && IS_SET( ch->act, ACT_MOUNTED ) )
	for ( wch = first_char; wch; wch = wch->next )
	   if ( wch->mount == ch )
	   {
		wch->mount = NULL;
		wch->position = POS_STANDING;
	   }

    REMOVE_BIT( ch->act, ACT_MOUNTED );

    while ( (obj = ch->last_carrying) != NULL )
	extract_obj( obj );

    char_from_room( ch );

    if ( !fPull )
    {
	location = NULL;

	if ( !location )
  	  location = get_room_index( wherehome( ch ) );

	if ( !location )
	  location = get_room_index( 1 );

	char_to_room( ch, location );

	act( AT_MAGIC, "$n appears from some strange swirling mists!", ch, NULL, NULL, TO_ROOM );
        ch->position = POS_RESTING;
	return;
    }

    if ( IS_NPC(ch) )
    {
	--ch->pIndexData->count;
	--nummobsloaded;
    }

    if ( ch->desc && ch->desc->original && IS_SET(ch->act, ACT_POLYMORPHED))
        do_revert( ch, "" );

    if ( ch->desc && ch->desc->original )
	do_return( ch, "" );

    for ( wch = first_char; wch; wch = wch->next )
	if ( wch->reply == ch )
	    wch->reply = NULL;

    UNLINK( ch, first_char, last_char, next, prev );

    /*
    if ( ch->desc )
    {
	if ( ch->desc->character != ch )
	    bug( "Extract_char: char's descriptor points to another char", 0 );
	else
	{
	    ch->desc->character = NULL;
	    ch->desc = NULL;
	}
    }
    * Recycled with accounts.
    */
    if( ch->desc )
    {
       ch->desc->character = NULL;
       ch->desc->original = NULL;
       ch->desc = NULL;
    }

    return;
}


/*
 * Find a char in the room.
 */
CHAR_DATA *get_char_room( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *rch;
    int number, count, vnum;

    number = number_argument( argument, arg );
    if ( !str_cmp( arg, "self" ) )
	return ch;

    if ( get_trust(ch) >= LEVEL_SAVIOR && is_number( arg ) )
	vnum = atoi( arg );
    else
	vnum = -1;

    count  = 0;

    for ( rch = ch->in_room->first_person; rch; rch = rch->next_in_room )
	if ( can_see( ch, rch )
	&& ( nifty_is_name( arg, rch->name )
        || (!IS_NPC(rch) && nifty_is_name(arg, NAME(rch))) /* Disguise? */
	|| (IS_NPC(rch) && vnum == rch->pIndexData->vnum) ) )
	{
	    if ( number == 0 && !IS_NPC(rch) )
		return rch;
	    else
	    if ( ++count == number )
		return rch;
	}

    if ( vnum != -1 )
	return NULL;

    /* If we didn't find an exact match, run through the list of characters
       again looking for prefix matching, ie gu == guard.
       Added by Narn, Sept/96
    */
    count  = 0;
    for ( rch = ch->in_room->first_person; rch; rch = rch->next_in_room )
    {
/*	if ( !can_see( ch, rch ) || !nifty_is_name_prefix( arg, rch->name )
            || (IS_NPC(rch) && !nifty_is_name_prefix(arg, NAME(rch))) )
*/
        if( !can_see(ch, rch) || !(IS_NPC(rch) ? nifty_is_name_prefix( arg, rch->name )
                                              : nifty_is_name_prefix( arg, NAME(rch) ) 
                                             || nifty_is_name_prefix( arg, rch->name ) ) )
	    continue;
	if ( number == 0 && !IS_NPC(rch) )
	    return rch;
	else
	if ( ++count == number )
	    return rch;
    }

    return NULL;
}




/*
 * Find a char in the world.
 */
CHAR_DATA *get_char_world( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *wch;
    int number, count, vnum;

    number = number_argument( argument, arg );
    count  = 0;
    if ( !str_cmp( arg, "self" ) )
	return ch;

    /*
     * Allow reference by vnum for saints+			-Thoric
     */
      if ( get_trust(ch) >= LEVEL_SAVIOR && is_number( arg ) )
	vnum = atoi( arg );
    else
	vnum = -1;
    
    /* check the room for an exact match */
    for ( wch = ch->in_room->first_person; wch; wch = wch->next_in_room )
	if ( (nifty_is_name( arg, wch->name )
        ||  (!IS_NPC(wch) && nifty_is_name(arg, NAME(wch))) /*Disguise Bit? - Arcturus */
	||  (IS_NPC(wch) && vnum == wch->pIndexData->vnum)) && is_wizvis(ch,wch))	
	{
	    if ( number == 0 && !IS_NPC(wch) )
		return wch;
	    else
	    if ( ++count == number )
		return wch;
	}

    count = 0;

    /* check the world for an exact match */
    for ( wch = first_char; wch; wch = wch->next )
	if ( (nifty_is_name( arg, wch->name )
        || (!IS_NPC(wch) && nifty_is_name(arg, NAME(wch))) /* Disguise Bit? -Arcturus */
	||  (IS_NPC(wch) && vnum == wch->pIndexData->vnum)) && is_wizvis(ch,wch) )
	{
	    if ( number == 0 && !IS_NPC(wch) )
		return wch;
	    else
	    if ( ++count == number  )
		return wch;
	}

    /* bail out if looking for a vnum match */
    if ( vnum != -1 )
	return NULL;

    /*
     * If we didn't find an exact match, check the room for
     * for a prefix match, ie gu == guard.
     * Added by Narn, Sept/96
     */
    count  = 0;
    for ( wch = ch->in_room->first_person; wch; wch = wch->next_in_room )
    {
/*	if ( !nifty_is_name_prefix( arg, wch->name ) 
             || (IS_NPC(wch) && !nifty_is_name_prefix(arg, NAME(wch))) ) */
        if( !(IS_NPC(wch) ? nifty_is_name_prefix( arg, wch->name )
                                              : nifty_is_name_prefix( arg, NAME(wch) )
                                             || nifty_is_name_prefix( arg, wch->name ) ) )
	    continue;
	if ( number == 0 && !IS_NPC(wch) && is_wizvis(ch,wch))
	    return wch;
	else
	if ( ++count == number  && is_wizvis(ch, wch) )
	    return wch;
    }

    /*
     * If we didn't find a prefix match in the room, run through the full list
     * of characters looking for prefix matching, ie gu == guard.
     * Added by Narn, Sept/96
     */
    count  = 0;
    for ( wch = first_char; wch; wch = wch->next )
    {
/*
	if ( !nifty_is_name_prefix( arg, wch->name ) 
             || (IS_NPC(wch) && !nifty_is_name_prefix(arg, NAME(wch))) )
*/
        if( !(IS_NPC(wch) ? nifty_is_name_prefix( arg, wch->name )
                                              : nifty_is_name_prefix( arg, NAME(wch) )
                                             || nifty_is_name_prefix( arg, wch->name ) ) )
	    continue;
	if ( number == 0 && !IS_NPC(wch) && is_wizvis(ch, wch) )
	    return wch;
	else
	if ( ++count == number  && is_wizvis(ch, wch) )
	    return wch;
    }
    return NULL;
}



/*
 * Find some object with a given index data.
 * Used by area-reset 'P', 'T' and 'H' commands.
 */
OBJ_DATA *get_obj_type( OBJ_INDEX_DATA *pObjIndex )
{
    OBJ_DATA *obj;

    for ( obj = last_object; obj; obj = obj->prev )
	if ( obj->pIndexData == pObjIndex )
	    return obj;

    return NULL;
}


/*
 * Find an obj in a list.
 */
OBJ_DATA *get_obj_list( CHAR_DATA *ch, char *argument, OBJ_DATA *list )
{
    char arg[MAX_INPUT_LENGTH];
    OBJ_DATA *obj;
    int number;
    int count;

    number = number_argument( argument, arg );
    count  = 0;
    for ( obj = list; obj; obj = obj->next_content )
	if ( can_see_obj( ch, obj ) && nifty_is_name( arg, obj->name ) )
	    if ( (count += obj->count) >= number )
		return obj;

    /* If we didn't find an exact match, run through the list of objects
       again looking for prefix matching, ie swo == sword.
       Added by Narn, Sept/96
    */
    count = 0;
    for ( obj = list; obj; obj = obj->next_content )
	if ( can_see_obj( ch, obj ) && nifty_is_name_prefix( arg, obj->name ) )
	    if ( (count += obj->count) >= number )
		return obj;

    return NULL;
}

/*
 * Find an obj in a list...going the other way			-Thoric
 */
OBJ_DATA *get_obj_list_rev( CHAR_DATA *ch, char *argument, OBJ_DATA *list )
{
    char arg[MAX_INPUT_LENGTH];
    OBJ_DATA *obj;
    int number;
    int count;

    number = number_argument( argument, arg );
    count  = 0;
    for ( obj = list; obj; obj = obj->prev_content )
	if ( can_see_obj( ch, obj ) && nifty_is_name( arg, obj->name ) )
	    if ( (count += obj->count) >= number )
		return obj;

    /* If we didn't find an exact match, run through the list of objects
       again looking for prefix matching, ie swo == sword.
       Added by Narn, Sept/96
    */
    count = 0;
    for ( obj = list; obj; obj = obj->prev_content )
	if ( can_see_obj( ch, obj ) && nifty_is_name_prefix( arg, obj->name ) )
	    if ( (count += obj->count) >= number )
		return obj;

    return NULL;
}



/*
 * Find an obj in player's inventory.
 */
OBJ_DATA *get_obj_carry( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    OBJ_DATA *obj;
    int number, count, vnum;

    number = number_argument( argument, arg );
    if ( is_number( arg ) )
	vnum = atoi( arg );
    else
	vnum = -1;

    count  = 0;
    for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
	if ( obj->wear_loc == WEAR_NONE
	&&   can_see_obj( ch, obj )
	&&  (nifty_is_name( arg, obj->name ) || obj->pIndexData->vnum == vnum) )
	    if ( (count += obj->count) >= number )
		return obj;

    if ( vnum != -1 )
	return NULL;

    /* If we didn't find an exact match, run through the list of objects
       again looking for prefix matching, ie swo == sword.
       Added by Narn, Sept/96
    */
    count = 0;
    for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
	if ( obj->wear_loc == WEAR_NONE
	&&   nifty_is_name_prefix( arg, obj->name ) )
	    if ( (count += obj->count) >= number )
		return obj;

    return NULL;
}



/*
 * Find an obj in player's equipment.
 */
OBJ_DATA *get_obj_wear( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    OBJ_DATA *obj;
    int number, count, vnum;

    if ( !ch )
    {
       bug( "get_obj_wear: null ch" );
    }

    number = number_argument( argument, arg );

    if ( is_number( arg ) )
	vnum = atoi( arg );
    else
	vnum = -1;

    count  = 0;
    for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
	if ( obj->wear_loc != WEAR_NONE
	&&  (nifty_is_name( arg, obj->name ) || obj->pIndexData->vnum == vnum) )
	    if ( ++count == number )
		return obj;

    if ( vnum != -1 )
	return NULL;

    /* If we didn't find an exact match, run through the list of objects
       again looking for prefix matching, ie swo == sword.
       Added by Narn, Sept/96
    */
    count = 0;
    for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
	if ( obj->wear_loc != WEAR_NONE
	&&   nifty_is_name_prefix( arg, obj->name ) )
	    if ( ++count == number )
		return obj;

    return NULL;
}



/*
 * Find an obj in the room or in inventory.
 */
OBJ_DATA *get_obj_here( CHAR_DATA *ch, char *argument )
{
    OBJ_DATA *obj;

    if ( !ch || !ch->in_room ) 
       return NULL;

    obj = get_obj_list_rev( ch, argument, ch->in_room->last_content );
    if ( obj )
	return obj;

    if ( ( obj = get_obj_carry( ch, argument ) ) != NULL )
	return obj;

    if ( ( obj = get_obj_wear( ch, argument ) ) != NULL )
	return obj;

    return NULL;
}



/*
 * Find an obj in the world.
 */
OBJ_DATA *get_obj_world( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    OBJ_DATA *obj;
    int number, count, vnum;

    if (!ch)
       return NULL;

    if ( ( obj = get_obj_here( ch, argument ) ) != NULL )
	return obj;

    number = number_argument( argument, arg );

    /*
     * Allow reference by vnum for saints+			-Thoric
     */
    if ( is_number( arg ) )
	vnum = atoi( arg );
    else
	vnum = -1;

    count  = 0;
    for ( obj = first_object; obj; obj = obj->next )
	if ( can_see_obj( ch, obj ) && (nifty_is_name( arg, obj->name )
	||   vnum == obj->pIndexData->vnum) )
	    if ( (count += obj->count) >= number )
		return obj;

    /* bail out if looking for a vnum */
    if ( vnum != -1 )
	return NULL;

    /* If we didn't find an exact match, run through the list of objects
       again looking for prefix matching, ie swo == sword.
       Added by Narn, Sept/96
    */
    count  = 0;
    for ( obj = first_object; obj; obj = obj->next )
	if ( can_see_obj( ch, obj ) && nifty_is_name_prefix( arg, obj->name ) )
	    if ( (count += obj->count) >= number )
		return obj;

    return NULL;
}


/*
 * How mental state could affect finding an object		-Thoric
 * Used by get/drop/put/quaff/recite/etc
 * Increasingly freaky based on mental state and drunkeness
 */
bool ms_find_obj( CHAR_DATA *ch )
{
    int ms = ch->mental_state;
    int drunk = IS_NPC(ch) ? 0 : ch->pcdata->condition[COND_DRUNK];
    char *t;

    /*
     * we're going to be nice and let nothing weird happen unless
     * you're a tad messed up
     */
    drunk = UMAX( 1, drunk );
    if ( abs(ms) + (drunk/3) < 30 )
	return FALSE;
    if ( (number_percent() + (ms < 0 ? 15 : 5))> abs(ms)/2 + drunk/4 )
	return FALSE;
    if ( ms > 15 )	/* range 1 to 20 */
	switch( number_range( UMAX(1, (ms/5-15)), (ms+4) / 5 ) )
	{
	    default:
	    case  1: t="As you reach for it, you forgot what it was...\n\r";					break;
	    case  2: t="As you reach for it, your hand dissolves!\n\r";               				break;
	    case  3: t="As you reach for it, it crawls away from you.\n\r";		          		break;
	    case  4: t="You grab frantically for it, but can't seem to get a hold of it...\n\r";		break;
	    case  5: t="It disappears as soon as you touch it!\n\r";						break;
	    case  6: t="You would if it would stay still!\n\r";							break;
	    case  7: t="Whoa!  It's covered in blood!  Ack!  Ick!\n\r";						break;
	    case  8: t="You gasp in awe as lasers fire at you from it!\n\r";	                                break;
	    case  9: t="You reach for it, then notice the back of your hand is growing something!\n\r";		break;
	    case 10: t="As you grasp it, it shatters into tiny shards which bite into your flesh!\n\r";		break;
	    case 11: t="Your hand passes through it.\n\r";			                              	break;
	    case 12: t="You just don't want to!\n\r";							        break;
	    case 13: t="You hold the universe in the palm of your hand!\n\r";					break;
	    case 14: t="It streaks from color to color dancing away from you.\n\r";				break;
	    case 15: t="Your mother smacks your hand... 'NO!'\n\r";						break;
	    case 16: t="You're too busy talking to the mechanical elves!\n\r";                          	break;
	    case 17: t="You stop reaching for it as it screams out at you in pain!\n\r";			break;
	    case 18: t="What about the millions of burrow-maggots feasting on your arm?\n\r";	        	break;
	    case 19: t="That doesn't matter anymore... you've found the true answer to everything!\n\r";	break;
	    case 20: t="A supreme entity has no need for such petty things.\n\r";				break;
	}
    else
    {
	int sub = URANGE(1, abs(ms)/2 + drunk, 60);
	switch( number_range( 1, sub/10 ) )
	{
	    default:
	    case  1: t="You're busy twitching...\n\r";				break;
	    case  2: t="No!\n\r";					break;
	    case  3: t="It's just beyond your grasp...\n\r";				break;
	    case  4: t="...but it's under a pile of other stuff...\n\r";		break;
	    case  5: t="You go to reach for it, but find your crotch instead.\n\r";	break;
	    case  6: t="Which one? I see two... no three...\n\r";			break;
	}
    }
    send_to_char( t, ch );
    return TRUE;
}


/*
 * Generic get obj function that supports optional containers.	-Thoric
 * currently only used for "eat" and "quaff".
 */
OBJ_DATA *find_obj( CHAR_DATA *ch, char *argument, bool carryonly )
{
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    OBJ_DATA *obj;

    argument = one_argument( argument, arg1 );
    argument = one_argument( argument, arg2 );

    if ( !str_cmp( arg2, "from" )
    &&   argument[0] != '\0' )
	argument = one_argument( argument, arg2 );

    if ( arg2[0] == '\0' )
    {
	if ( carryonly && ( obj = get_obj_carry( ch, arg1 ) ) == NULL )
	{
	    send_to_char( "You do not have that item.\n\r", ch );
	    return NULL;
	}
	else
	if ( !carryonly && ( obj = get_obj_here( ch, arg1 ) ) == NULL )
	{
	    act( AT_PLAIN, "I see no $T here.", ch, NULL, arg1, TO_CHAR );
	    return NULL;
	}
	return obj;
    }
    else
    {
	OBJ_DATA *container;
	
	if ( carryonly
	&& ( container = get_obj_carry( ch, arg2 ) ) == NULL
	&& ( container = get_obj_wear( ch, arg2 ) ) == NULL )
	{
	    send_to_char( "You do not have that item.\n\r", ch );
	    return NULL;
	}
	if ( !carryonly && ( container = get_obj_here( ch, arg2 ) ) == NULL )
	{
	    act( AT_PLAIN, "I see no $T here.", ch, NULL, arg2, TO_CHAR );
	    return NULL;
	}
	
	if ( !IS_OBJ_STAT(container, ITEM_COVERING )
	&&    IS_SET(container->value[1], CONT_CLOSED) )
	{
	    act( AT_PLAIN, "The $d is closed.", ch, NULL, container->name, TO_CHAR );
	    return NULL;
	}

	obj = get_obj_list( ch, arg1, container->first_content );
	if ( !obj )
	    act( AT_PLAIN, IS_OBJ_STAT(container, ITEM_COVERING) ?
		"I see nothing like that beneath $p." :
		"I see nothing like that in $p.",
		ch, container, NULL, TO_CHAR );
	return obj;
    }
    return NULL;
}

int get_obj_number( OBJ_DATA *obj )
{
    return obj->count;
}


/*
 * Return weight of an object, including weight of contents.
 */
int get_obj_weight( OBJ_DATA *obj )
{
    int weight;

    weight = obj->weight * obj->count; 

    for ( obj = obj->first_content; obj; obj = obj->next_content )
	weight += get_obj_weight( obj );
    return weight;
}



/*
 * True if room is dark.
 */
bool room_is_dark( ROOM_INDEX_DATA *pRoomIndex )
{
    if ( !pRoomIndex )
    {
	bug( "room_is_dark: NULL pRoomIndex", 0 );
	return TRUE;
    }

    if ( pRoomIndex->light > 0 )
	return FALSE;

    if( pRoomIndex->sector_type == SECT_FIRE ) 
        return FALSE;

    if ( IS_SET(pRoomIndex->room_flags, ROOM_DARK) )
	return TRUE;

    if ( pRoomIndex->sector_type == SECT_INSIDE
    ||   pRoomIndex->sector_type == SECT_CITY )
	return FALSE;

    if ( time_info.sunlight == SUN_SET
    ||   time_info.sunlight == SUN_DARK )
	return TRUE;

    return FALSE;
}



/*
 * True if room is private.
 */
bool room_is_private( CHAR_DATA *ch , ROOM_INDEX_DATA *pRoomIndex )
{
    CHAR_DATA *rch;
    int count;
    HOME_DATA *home;

    if ( !ch )
    {
	bug( "room_is_private: NULL ch", 0 );
      return FALSE; 
    }
    
    if ( !pRoomIndex )
    {
	bug( "room_is_private: NULL pRoomIndex", 0 );
	return FALSE;
    }
    
/* Player home stuff */
    if ( IS_SET(pRoomIndex->room_flags, ROOM_PLR_HOME) )
    {
       if( IS_NPC( ch ) ) /* Keep mobs out. */
           return TRUE;
       home = get_home_by_vnum( pRoomIndex->vnum );
       if( home == NULL )
       {
           bug( "Bad home vnum %d.", pRoomIndex->vnum );
           /* Protect the bad player homes */
           return TRUE;
       }
       /* Is this player home mine? */
       if( !str_cmp( home->player, ch->name ) )
           return FALSE;
       return TRUE; 
    }

/* Old stuff
    if( IS_SET( pRoomIndex->room_flags, ROOM_PLR_HOME && !ch->plr_home )
        return TRUE;
    else
    {
       if( IS_SET( pRoomIndex->room_flags, ROOM_PLR_HOME ) && ch->plr_home )
       {
          if( pRoomIndex->vnum < ch->plr_home->firstroom 
           || pRoomIndex->vnum >  ch->plr_home->lastroom  )
             return TRUE; 
       } 
    }
 */
    count = 0;

    for ( rch = pRoomIndex->first_person; rch; rch = rch->next_in_room )
	count++;

    if ( IS_SET(pRoomIndex->room_flags, ROOM_PRIVATE)  && count >= 2 )
	return TRUE;

    return FALSE;
}



/*
 * True if char can see victim.
 */
bool can_see( CHAR_DATA *ch, CHAR_DATA *victim )
{
    if (!victim)
       return FALSE;

    if ( victim->position == POS_FIGHTING || victim->position < POS_SLEEPING )
       return TRUE;

    if ( !ch )
    {
      if ( IS_AFFECTED(victim, AFF_INVISIBLE)
      ||   IS_AFFECTED(victim, AFF_HIDE)
      ||   IS_SET(victim->act, PLR_WIZINVIS) 
      ||   IS_SET(victim->act, ACT_MOBINVIS) )
	return FALSE;
      else
	return TRUE;
    }

    if ( ch == victim )
	return TRUE;

    if ( !IS_NPC(victim)
    &&   IS_SET(victim->act, PLR_WIZINVIS)
    &&   get_trust( ch ) < victim->pcdata->wizinvis )
	return FALSE;

    if ( victim->position == POS_FIGHTING || victim->position < POS_SLEEPING )
       return TRUE;

/* A little redundant? Arcturus
    if ( victim->position == POS_FIGHTING || victim->position < POS_SLEEPING )
       return TRUE;
*/
    /* SB */
    if ( IS_NPC(victim)
    &&  !IS_NPC(ch)   
    &&   IS_SET(victim->act, ACT_MOBINVIS)
    &&   get_trust( ch ) < UMAX(LEVEL_IMMORTAL, victim->mobinvis) )
        return FALSE;

    if ( !IS_IMMORTAL(ch) && !IS_NPC(victim) && !victim->desc 
    &&    get_timer(victim, TIMER_RECENTFIGHT) > 0
    &&  (!victim->switched)  )
	return FALSE;

    if ( !IS_NPC(ch) && IS_SET(ch->act, PLR_HOLYLIGHT) )
	return TRUE;
	
    /* The miracle cure for blindness? -- Altrag */
    if ( !IS_AFFECTED(ch, AFF_TRUESIGHT) )
    {
	if ( IS_AFFECTED(ch, AFF_BLIND) )
	  return FALSE;

	if ( room_is_dark( ch->in_room ) && !IS_AFFECTED(ch, AFF_INFRARED) )
	  return FALSE;

	if ( IS_AFFECTED(victim, AFF_HIDE)
	&&   !IS_AFFECTED(ch, AFF_DETECT_HIDDEN)
	&&   !victim->fighting 
	&& !(ch->race == RACE_DUINUOGWUIN && GET_AGE(ch) >= 75))
	  return FALSE;
        
        if ( ch->race == RACE_DEFEL && victim->race == RACE_DEFEL )
          return TRUE;
          
	if ( IS_AFFECTED(victim, AFF_INVISIBLE)
	&&  !IS_AFFECTED(ch, AFF_DETECT_INVIS) 
	&& !(ch->race == RACE_DUINUOGWUIN && GET_AGE(ch) >= 75))
	  return FALSE;

    }

    return TRUE;
}



/*
 * True if char can see obj.
 */
bool can_see_obj( CHAR_DATA *ch, OBJ_DATA *obj )
{
    if( obj == NULL )
    {
       bug( "can_see_obj NULL OBJ: %s in room %d", ch->name, ch->in_room->vnum );
       return FALSE;
    }
    if ( !IS_NPC(ch) && IS_SET(ch->act, PLR_HOLYLIGHT) )
	return TRUE;
    if ( IS_OBJ_STAT( obj, ITEM_BURRIED ) )
	return FALSE;

    if ( IS_AFFECTED( ch, AFF_BLIND ) && !IS_AFFECTED(ch, AFF_TRUESIGHT) )
	return FALSE;

    if ( IS_OBJ_STAT(obj, ITEM_HIDDEN) )
	return FALSE;

    if ( obj->item_type == ITEM_LIGHT && obj->value[2] != 0 )
	return TRUE;

    if ( room_is_dark( ch->in_room ) && !IS_AFFECTED(ch, AFF_INFRARED) )
	return FALSE;

    if ( IS_OBJ_STAT(obj, ITEM_INVIS)
    &&   !IS_AFFECTED(ch, AFF_DETECT_INVIS) && !IS_AFFECTED(ch, AFF_TRUESIGHT) 
	&& !(ch->race == RACE_DUINUOGWUIN && GET_AGE(ch) >= 75))

	return FALSE;

    return TRUE;
}



/*
 * True if char can drop obj.
 */
bool can_drop_obj( CHAR_DATA *ch, OBJ_DATA *obj )
{
    if ( !IS_OBJ_STAT(obj, ITEM_NODROP) )	
	return TRUE;

    if ( !IS_NPC(ch) && get_trust(ch) >= LEVEL_IMMORTAL )
	return TRUE;

    if ( IS_NPC(ch) && ch->pIndexData->vnum == 3 )
	return TRUE;

    return FALSE;
}


/*
 * Return ascii name of an item type.
 */
char *item_type_name( OBJ_DATA *obj )
{
    if ( obj->item_type < 1 || obj->item_type > MAX_ITEM_TYPE )
    {
	bug( "Item_type_name: unknown type %d.", obj->item_type );
	return "(unknown)";
    }

    return o_types[obj->item_type];
}



/*
 * Return ascii name of an affect location.
 */
char *affect_loc_name( int location )
{
    switch ( location )
    {
    case APPLY_NONE:		return "none";
    case APPLY_STR:		return "strength";
    case APPLY_DEX:		return "dexterity";
    case APPLY_INT:		return "intelligence";
    case APPLY_WIS:		return "wisdom";
    case APPLY_CON:		return "constitution";
    case APPLY_CHA:		return "charisma";
    case APPLY_LCK:		return "luck";
    case APPLY_SEX:		return "sex";
    case APPLY_LEVEL:		return "level";
    case APPLY_AGE:		return "age";
    case APPLY_MANA:		return "mana";
    case APPLY_HIT:		return "hp";
    case APPLY_MOVE:		return "moves";
    case APPLY_GOLD:		return "gold";
    case APPLY_EXP:		return "experience";
    case APPLY_AC:		return "armor class";
    case APPLY_HITROLL:		return "hit roll";
    case APPLY_SNIPERWEAPON:	return "Sniper Rifle";
    case APPLY_LEECH:		return "Leech Remove Me";
    case APPLY_EVADE:		return "Evade";
    case APPLY_DAMCAP:		return "damcap remove me";
    case APPLY_DAMROLL:		return "damage roll";
    case APPLY_SAVING_POISON:	return "save vs poison";
    case APPLY_SAVING_ROD:	return "save vs rod";
    case APPLY_SAVING_PARA:	return "save vs paralysis";
    case APPLY_SAVING_BREATH:	return "save vs breath";
    case APPLY_SAVING_SPELL:	return "save vs spell";
    case APPLY_HEIGHT:		return "height";
    case APPLY_WEIGHT:		return "weight";
    case APPLY_AFFECT:		return "affected_by";
    case APPLY_RESISTANT:	return "resistant";
    case APPLY_IMMUNE:		return "immune";
    case APPLY_SUSCEPTIBLE:	return "susceptible";
    case APPLY_BACKSTAB:	return "backstab";
    case APPLY_PICK:		return "pick";
    case APPLY_TRACK:		return "track";
    case APPLY_STEAL:		return "steal";
    case APPLY_SNEAK:		return "sneak";
    case APPLY_HIDE:		return "hide";
    case APPLY_PALM:		return "palm";
    case APPLY_DETRAP:		return "detrap";
    case APPLY_DODGE:		return "dodge";
    case APPLY_PEEK:		return "peek";
    case APPLY_SCAN:		return "scan";
    case APPLY_GOUGE:		return "gouge";
    case APPLY_SEARCH:		return "search";
    case APPLY_MOUNT:		return "mount";
    case APPLY_DISARM:		return "disarm";
    case APPLY_KICK:		return "kick";
    case APPLY_NEGOTIATE:       return "negotiate";
    case APPLY_PARRY:		return "parry";
    case APPLY_BASH:		return "bash";
    case APPLY_STUN:		return "stun";
    case APPLY_PUNCH:		return "punch";
    case APPLY_CLIMB:		return "climb";
    case APPLY_GRIP:		return "grip";
    case APPLY_SCRIBE:		return "scribe";
    case APPLY_BREW:		return "brew";
    case APPLY_WEAPONSPELL:	return "weapon spell";
    case APPLY_WEARSPELL:	return "wear spell";
    case APPLY_REMOVESPELL:	return "remove spell";
    case APPLY_ITEM_SKILL:       return "item skill";
    case APPLY_MENTALSTATE:	return "mental state";
    case APPLY_EMOTION:		return "emotional state";
    case APPLY_STRIPSN:		return "dispel";
    case APPLY_REMOVE:		return "remove";
    case APPLY_DIG:		return "dig";
    case APPLY_FULL:		return "hunger";
    case APPLY_THIRST:		return "thirst";
    case APPLY_DRUNK:		return "drunk";
    case APPLY_BLOOD:		return "blood";
    case APPLY_VIBRO:		return "vibro-blades";
    case APPLY_BLASTERS:	return "blasters";
    case APPLY_SWORDS:		return "swords";
    case APPLY_LIGHTSABERS:	return "lightsabers";
    case APPLY_UNARMED:		return "unarmed combat";
    case APPLY_HYPERSPEED:	return "hyperspeed";
	case APPLY_REALSPEED:	return "realspeed";
	case APPLY_LASERS:	return "lasers";
	case APPLY_MAXSHIELD:	return "maxshield";
	case APPLY_MAXENERGY:	return "maxenergy";
	case APPLY_MAXMISSILES:	return "missiles";
	case APPLY_MAXROCKETS:	return "rockets";
	case APPLY_MAXTORPEDOS:	return "torpedos";
	case APPLY_TRACTORBEAM:	return "tractorbeam";
	case APPLY_COMM:	return "comm";
	case APPLY_SENSOR:	return "sensor";
	case APPLY_ASTRO_ARRAY:	return "astro array";
	case APPLY_CHAFF:	return "chaff";
	case APPLY_MANUEVER:	return "manuever";
	case APPLY_LASERDAMAGE:	return "laser damage";
	case APPLY_SALVO:	return "salvo system";
	case APPLY_MAGIC_RESISTANCE:	return "magic resistance remove me";
	case APPLY_DAMAGE_RESISTANCE:	return "damage resistance";
	case APPLY_ATTACK_SPEED:	return "attack speed";
	case APPLY_NUM_ATTACKS:	return "number of attacks";
        case APPLY_IONS:        return "ions";
        case APPLY_ENGINE:      return "engine";
        case APPLY_GENERATOR: return "shield generator";
        case APPLY_HASSEMBLY: return "hyperdrive assembly";
        case APPLY_OVERDRIVE: return "SLAM overdrive node";
        case APPLY_LASERBATTERY: return "laser battery";
        case APPLY_ARMOR: return "ship armor";
        case APPLY_CARGO: return "cargo space";
        case APPLY_MLAUNCHER: return "missile launcher";
        case APPLY_TLAUNCHER: return "torpedo launcher";
        case APPLY_RLAUNCHER: return "rocket launcher";
        case APPLY_SIMULATOR: return "ship simulation moderator";
        case APPLY_WHIPS:     return "whips";
        case APPLY_BLUDGEONS: return "bludgeons";
        case APPLY_CLOAK:     return "cloaking device";
        case APPLY_AXES:      return "axes";
        case APPLY_FLAMETHROWERS: return "flamethrowers";
        case APPLY_BOWCASTERS:    return "bowcasters";
        case APPLY_SLUGTHROWERS:  return "slugthrowers";
        case APPLY_FORCEPIKES:    return "force pikes";
        case APPLY_PICKSHIPLOCK:  return "pick ship lock";
        case APPLY_TUCK:          return "tuck";
    }

    bug( "Affect_location_name: unknown location %d.", location );
    return "(unknown)";
}



/*
 * Return ascii name of an affect bit vector.
 */
char *affect_bit_name( int vector )
{
    static char buf[512];

    buf[0] = '\0';
    if ( vector & AFF_BLIND         ) strcat( buf, " blind"         );
    if ( vector & AFF_INVISIBLE     ) strcat( buf, " invisible"     );
    if ( vector & AFF_DETECT_EVIL   ) strcat( buf, " detect_evil"   );
    if ( vector & AFF_DETECT_INVIS  ) strcat( buf, " detect_invis"  );
    if ( vector & AFF_DETECT_MAGIC  ) strcat( buf, " detect_magic"  );
    if ( vector & AFF_DETECT_HIDDEN ) strcat( buf, " detect_hidden" );
    if ( vector & AFF_WEAKEN        ) strcat( buf, " weaken"        );
    if ( vector & AFF_SANCTUARY     ) strcat( buf, " sanctuary"     );
    if ( vector & AFF_MASKED_AURA     ) strcat( buf, " masked_aura"   );
    if ( vector & AFF_INFRARED      ) strcat( buf, " infrared"      );
    if ( vector & AFF_TRACING         ) strcat( buf, " tracing"      );
    if ( vector & AFF_REGEN         ) strcat( buf, " regeneration"  );
    if ( vector & AFF_POISON        ) strcat( buf, " poison"        );
    if ( vector & AFF_PROTECT       ) strcat( buf, " protect"       );
    if ( vector & AFF_PARALYSIS     ) strcat( buf, " paralysis"     );
    if ( vector & AFF_SLEEP         ) strcat( buf, " sleep"         );
    if ( vector & AFF_SNEAK         ) strcat( buf, " sneak"         );
    if ( vector & AFF_HIDE          ) strcat( buf, " hide"          );
    if ( vector & AFF_CHARM         ) strcat( buf, " charm"         );
    if ( vector & AFF_FLYING        ) strcat( buf, " flying"        );
    if ( vector & AFF_PASS_DOOR     ) strcat( buf, " pass_door"     );
    if ( vector & AFF_FLOATING      ) strcat( buf, " floating"      );
    if ( vector & AFF_TRUESIGHT     ) strcat( buf, " true_sight"    );
    if ( vector & AFF_DETECTTRAPS   ) strcat( buf, " detect_traps"  );
    if ( vector & AFF_SCRYING       ) strcat( buf, " scrying"       );
    if ( vector & AFF_DIPIMMUNITY   ) strcat( buf, " dip_immunity"  );
    if ( vector & AFF_SIT_AWARE     ) strcat( buf, " sit_aware"     );
    if ( vector & AFF_BERSERK       ) strcat( buf, " berserk"       );
    if ( vector & AFF_AQUA_BREATH   ) strcat( buf, " aqua_breath"   );
    if ( vector & AFF_SILVERTONGUE  ) strcat( buf, " silvertongue"     );
    if ( vector & AFF_WARD_MAGIC    ) strcat( buf, " ward_magic"     );
    if ( vector & AFF_WARD_DEATH    ) strcat( buf, " ward_death"     );
    return ( buf[0] != '\0' ) ? buf+1 : "none";
}



/*
 * Return ascii name of extra flags vector.
 */
char *extra_bit_name( int extra_flags )
{
    static char buf[512];

    buf[0] = '\0';
    if ( extra_flags & ITEM_GLOW         ) strcat( buf, " glow"         );
    if ( extra_flags & ITEM_HUM          ) strcat( buf, " hum"          );
    if ( extra_flags & ITEM_TWO_HANDED   ) strcat( buf, " two handed"   );
    if ( extra_flags & ITEM_HUTT_SIZE    ) strcat( buf, " hutt_size"    );
    if ( extra_flags & ITEM_CONTRABAND   ) strcat( buf, " contraband"   );
    if ( extra_flags & ITEM_INVIS        ) strcat( buf, " invis"        );
    if ( extra_flags & ITEM_MAGIC        ) strcat( buf, " magic"        );
    if ( extra_flags & ITEM_NODROP       ) strcat( buf, " nodrop"       );
    if ( extra_flags & ITEM_BLESS        ) strcat( buf, " bless"        );
    if ( extra_flags & ITEM_ANTI_GOOD    ) strcat( buf, " anti-good"    );
    if ( extra_flags & ITEM_ANTI_EVIL    ) strcat( buf, " anti-evil"    );
    if ( extra_flags & ITEM_ANTI_NEUTRAL ) strcat( buf, " anti-neutral" );
    if ( extra_flags & ITEM_NOREMOVE     ) strcat( buf, " noremove"     );
    if ( extra_flags & ITEM_INVENTORY    ) strcat( buf, " inventory"    );
    if ( extra_flags & ITEM_DEATHROT   ) strcat( buf, " rotting"	);
/*    if ( extra_flags & ITEM_ANTI_SOLDIER ) strcat( buf, " anti-soldier" ); */
/*    if ( extra_flags & ITEM_ANTI_THIEF   ) strcat( buf, " anti-thief"   ); */
    if ( extra_flags & ITEM_EXPOSED )      strcat( buf, " exposed" );
    if ( extra_flags & ITEM_RECHARGE )     strcat( buf, " recharge" );
    if ( extra_flags & ITEM_DROID  )       strcat( buf, " droid"  );
    if ( extra_flags & ITEM_ANTI_JEDI    ) strcat( buf, " anti-jedi"    );
    if ( extra_flags & ITEM_ANTI_SITH    ) strcat( buf, " anti-sith"    );
    if ( extra_flags & ITEM_ANTI_PILOT   ) strcat( buf, " anti-pilot"   );
    if ( extra_flags & ITEM_SMALL_SIZE   ) strcat( buf, " small_size"   );
    if ( extra_flags & ITEM_LARGE_SIZE   ) strcat( buf, " large_size"   );
    if ( extra_flags & ITEM_STOLEN       ) strcat( buf, " stolen"     );
    if ( extra_flags & ITEM_AUTOMATIC    ) strcat( buf, " automatic"         );
    if ( extra_flags & ITEM_RELIC 	 ) strcat( buf, " relic" );
    if ( extra_flags & ITEM_PROTOTYPE    ) strcat( buf, " prototype"    );
    if ( extra_flags & ITEM_HUMAN_SIZE   ) strcat( buf, " human_size"   );
    return ( buf[0] != '\0' ) ? buf+1 : "none";
}

/*
 * Return ascii name of magic flags vector. - Scryn
 */
char *magic_bit_name( int magic_flags )
{
    static char buf[512];

    buf[0] = '\0';
    if ( magic_flags & ITEM_RETURNING     ) strcat( buf, " returning"     );
    return ( buf[0] != '\0' ) ? buf+1 : "none";
}

/*
 * Set off a trap (obj) upon character (ch)			-Thoric
 */
ch_ret spring_trap( CHAR_DATA *ch, OBJ_DATA *obj )
{
      int dam;
      int typ;
      int lev;
      char *txt;
      char buf[MAX_STRING_LENGTH];
      ch_ret retcode;

      typ = obj->value[1];
      lev = obj->value[2];

      retcode = rNONE;
 
      switch(typ)
      {
       default:
	 txt = "hit by a trap";					break;
       case TRAP_TYPE_POISON_GAS:
	 txt = "surrounded by a green cloud of gas";		break;
       case TRAP_TYPE_POISON_DART:
	 txt = "hit by a dart";					break;
       case TRAP_TYPE_POISON_NEEDLE:
	 txt = "pricked by a needle";				break;
       case TRAP_TYPE_POISON_DAGGER:
	 txt = "stabbed by a dagger";				break;
       case TRAP_TYPE_POISON_ARROW:
	 txt = "struck with an arrow";				break;
       case TRAP_TYPE_BLINDNESS_GAS:
	 txt = "surrounded by a red cloud of gas";		break;
       case TRAP_TYPE_SLEEPING_GAS:
	 txt = "surrounded by a yellow cloud of gas";		break;
       case TRAP_TYPE_FLAME:
	 txt = "struck by a burst of flame";			break;
       case TRAP_TYPE_EXPLOSION:
	 txt = "hit by an explosion";				break;
       case TRAP_TYPE_ACID_SPRAY:
	 txt = "covered by a spray of acid";			break;
       case TRAP_TYPE_ELECTRIC_SHOCK:
	 txt = "suddenly shocked";				break;
       case TRAP_TYPE_BLADE:
	 txt = "sliced by a razor sharp blade";			break;
       case TRAP_TYPE_SEX_CHANGE:
	 txt = "surrounded by a mysterious aura";		break;
       case TRAP_TYPE_EXPLOSIVE:
         txt = "hit by an explosion";                           break;
       case TRAP_TYPE_MEDICINE:
         txt = "doused in chemicals";                           break;
      }

      dam = number_range( obj->value[2], obj->value[2] * 2);
      sprintf( buf, "You are %s!", txt );
      act( AT_HITME, buf, ch, NULL, NULL, TO_CHAR );
      sprintf( buf, "$n is %s.", txt );
      act( AT_ACTION, buf, ch, NULL, NULL, TO_ROOM );

      switch(typ)
      {
       default:
       case TRAP_TYPE_POISON_DART:
       case TRAP_TYPE_POISON_NEEDLE:
       case TRAP_TYPE_POISON_DAGGER:
       case TRAP_TYPE_POISON_ARROW:
	 retcode = obj_cast_spell( TYPE_MEDICINE + medicine_lookup("inflict poison"), lev, ch, ch, obj );
	 if ( retcode == rNONE )
	   retcode = damage( ch, ch, dam, TYPE_EXPLOSIVE );
	 break;
       case TRAP_TYPE_POISON_GAS:
	 retcode = obj_cast_spell( TYPE_MEDICINE + medicine_lookup("inflict poison"), lev, ch, ch, obj );
	 break;
       case TRAP_TYPE_BLINDNESS_GAS:
	 retcode = obj_cast_spell( TYPE_MEDICINE + medicine_lookup("inflict blindness"), lev, ch, ch, obj );
	 break;
       case TRAP_TYPE_SLEEPING_GAS:
	 retcode = obj_cast_spell( TYPE_MEDICINE + medicine_lookup("inflict sleep"), lev, ch, ch, obj );
	 break;
       case TRAP_TYPE_ACID_SPRAY:
	 retcode = obj_cast_spell( TYPE_MEDICINE + medicine_lookup("venunum fundo"), lev, ch, ch, obj );
	 break;
       case TRAP_TYPE_SEX_CHANGE:
	 break;
       case TRAP_TYPE_FLAME:
	 retcode = obj_cast_spell( TYPE_EXPLOSIVE + explosive_lookup("detonite"), lev, ch, ch, obj );
         if( retcode == rNONE )
            retcode = damage( ch, ch, dam, TYPE_EXPLOSIVE + explosive_lookup("detonite") );
	 break;
       case TRAP_TYPE_ELECTRIC_SHOCK:
         retcode = obj_cast_spell( skill_lookup( "force bolt" ), lev, ch, ch, obj );
         break;
       case TRAP_TYPE_BLADE:
         retcode = damage( ch, ch, dam, TYPE_EXPLOSIVE);
         break;
       case TRAP_TYPE_EXPLOSION:
         retcode = obj_cast_spell( TYPE_EXPLOSIVE, lev, ch, ch, obj );
         if( retcode == rNONE )
            retcode = damage( ch, ch, dam, TYPE_EXPLOSIVE );
         break;
       case TRAP_TYPE_EXPLOSIVE:
       /* This sucks 
        * - Lajos
         retcode = obj_cast_spell( TYPE_EXPLOSIVE+obj->value[4], lev, ch, ch, obj );
         if( retcode == rNONE )
            retcode = damage( ch, ch, dam, TYPE_EXPLOSIVE + obj->value[4] );
         break;
        */
         /* should be more like this */
          explode( obj );
          return rNONE;
          break;
       case TRAP_TYPE_MEDICINE:
         if( obj->value[4] )
            retcode = obj_cast_spell( TYPE_MEDICINE+obj->value[4], lev, ch, ch, obj );
         if( retcode == rNONE )
         {
            if( obj->value[5] )
               retcode = obj_cast_spell( TYPE_MEDICINE+obj->value[5], lev, ch, ch, obj );
         }
         break;         
      }
      --obj->value[0];
      if ( obj->value[0] <= 0 )
        extract_obj( obj );

      return retcode;
}

/*
 * Check an object for a trap					-Thoric
 */
ch_ret check_for_trap( CHAR_DATA *ch, OBJ_DATA *obj, int flag )
{
  OBJ_DATA *check;
  ch_ret    retcode;

  if ( !obj->first_content )
    return rNONE;

  retcode = rNONE;

  for ( check = obj->first_content; check; check = check->next_content )
    if ( check->item_type == ITEM_TRAP
    &&   IS_SET(check->value[3], flag) )
    {
      retcode = spring_trap( ch, check );
      if ( retcode != rNONE )
	return retcode;
    }
  return retcode;
}

/*
 * Check the room for a trap					-Thoric
 */
ch_ret check_room_for_traps( CHAR_DATA *ch, int flag )
{
    OBJ_DATA *check;
    ch_ret    retcode;
    CHAR_DATA *victim;
    bool safelink = FALSE;

    retcode = rNONE;

    if ( !ch )
      return rERROR;
    if ( !ch->in_room || !ch->in_room->first_content )
      return rNONE;
    
    for ( check = ch->in_room->first_content; check; check = check->next_content )
    {
        if ( check->item_type == ITEM_LANDMINE )
        { 
            if( flag == TRAP_ENTER_ROOM && check->value[5] == 1 ) 
            {
               explode (check);
               return rNONE; 
            }
        }
	else if ( check->item_type == ITEM_TRAP )
        {
           if( IS_SET(check->value[3], flag) )
	   {
	      retcode = spring_trap( ch, check );
	      if ( retcode != rNONE )
	         return retcode;
           }
	}
        else if( check->item_type == ITEM_GRENADE )
        {
           if( flag == TRAP_ENTER_ROOM &&  IS_SET( check->value[4], TRIGGER_PROXIMITY ) && check->value[5] == 1 )
           {
              safelink = FALSE;
              if( IS_SET( check->value[4], TRIGGER_SAFELINK ) )
              {
                  if( str_cmp( ch->name, check->armed_by ) )
                  {
                      for( victim = ch->in_room->first_person; victim; victim = victim->next_in_room )
                      {
                          if( victim == NULL )
                              continue;
                          if( IS_NPC( victim) )
                              continue;
                          if( !str_cmp( victim->name, check->armed_by ) )
                          {
                              safelink = TRUE;
                              break;
                          }
                      }
                  }
                  else
                      safelink = TRUE;
              }
              if( !safelink )
                  explode( check );
              else
              {
                  act( AT_RED, "$p flashes a red signal.", ch, check, NULL, TO_ROOM );
                  act( AT_RED, "$p flashes a red signal.", ch, check, NULL, TO_CHAR );
              }
              return rNONE;
           }
        }
    }
    return retcode;
}

/*
 * return TRUE if an object contains a trap			-Thoric
 */
bool is_trapped( OBJ_DATA *obj )
{
    OBJ_DATA *check;

    if ( !obj->first_content )
      return FALSE;

    for ( check = obj->first_content; check; check = check->next_content )
      if ( check->item_type == ITEM_TRAP && check->value[3] )
	return TRUE;

    return FALSE;
}

/*
 * If an object contains a trap, return the pointer to the trap	-Thoric
 */
OBJ_DATA *get_trap( OBJ_DATA *obj )
{
    OBJ_DATA *check;
    if(obj->item_type == ITEM_TRAP) //Test to see if obj type trap can
      return obj; // be caught without using reset traps for first_content etc.
    if ( !obj->first_content)
      return NULL;

    for ( check = obj->first_content; check; check = check->next_content )
      if ( check->item_type == ITEM_TRAP && check->value[3] )
	return check;

    return NULL;
}

/*
 * Remove an exit from a room					-Thoric
 */
void extract_exit( ROOM_INDEX_DATA *room, EXIT_DATA *pexit )
{
    UNLINK( pexit, room->first_exit, room->last_exit, next, prev );
    if ( pexit->rexit )
      pexit->rexit->rexit = NULL;
    STRFREE( pexit->keyword );
    STRFREE( pexit->description );
    DISPOSE( pexit );
}

/*
 * Remove a room
 */
void extract_room( ROOM_INDEX_DATA *room )
{
  bug( "extract_room: not implemented", 0 );
  /*
  (remove room from hash table)
  clean_room( room )
  DISPOSE( room );
   */
  return;
}

/*
 * clean out a room (leave list pointers intact )		-Thoric
 */
void clean_room( ROOM_INDEX_DATA *room )
{
   EXTRA_DESCR_DATA	*ed, *ed_next;
   EXIT_DATA		*pexit, *pexit_next;

   STRFREE( room->description );
   STRFREE( room->name );
   for ( ed = room->first_extradesc; ed; ed = ed_next )
   {
	ed_next = ed->next;
	STRFREE( ed->description );
	STRFREE( ed->keyword );
	DISPOSE( ed );
	top_ed--;
   }
   room->first_extradesc	= NULL;
   room->last_extradesc		= NULL;
   for ( pexit = room->first_exit; pexit; pexit = pexit_next )
   {
	pexit_next = pexit->next;
	STRFREE( pexit->keyword );
	STRFREE( pexit->description );
	DISPOSE( pexit );
	top_exit--;
   }
   room->first_exit = NULL;
   room->last_exit = NULL;
   room->room_flags = 0;
   room->sector_type = 0;
   room->light = 0;
}

/*
 * clean out an object (index) (leave list pointers intact )	-Thoric
 */
void clean_obj( OBJ_INDEX_DATA *obj )
{
	AFFECT_DATA *paf;
	AFFECT_DATA *paf_next;
	EXTRA_DESCR_DATA *ed;
	EXTRA_DESCR_DATA *ed_next;

	STRFREE( obj->name );
	STRFREE( obj->short_descr );
	STRFREE( obj->description );
	STRFREE( obj->action_desc );
	obj->item_type		= 0;
	obj->extra_flags	= 0;
	obj->wear_flags		= 0;
	obj->count		= 0;
	obj->weight		= 0;
	obj->cost		= 0;
	obj->value[0]		= 0;
	obj->value[1]		= 0;
	obj->value[2]		= 0;
	obj->value[3]		= 0;
	for ( paf = obj->first_affect; paf; paf = paf_next )
	{
	    paf_next    = paf->next;
	    DISPOSE( paf );
	    top_affect--;
	}
	obj->first_affect	= NULL;
	obj->last_affect	= NULL;
	for ( ed = obj->first_extradesc; ed; ed = ed_next )
	{
	    ed_next		= ed->next;
	    STRFREE( ed->description );
	    STRFREE( ed->keyword     );
	    DISPOSE( ed );
	    top_ed--;
	}
	obj->first_extradesc	= NULL;
	obj->last_extradesc	= NULL;
}

/*
 * clean out a mobile (index) (leave list pointers intact )	-Thoric
 */
void clean_mob( MOB_INDEX_DATA *mob )
{
	MPROG_DATA *mprog, *mprog_next;

	STRFREE( mob->player_name );
	STRFREE( mob->short_descr );
	STRFREE( mob->long_descr  );
	STRFREE( mob->description );
	mob->spec_fun	= NULL;
	mob->spec_2	= NULL;
	mob->pShop	= NULL;
	mob->rShop	= NULL;
	mob->progtypes	= 0;
	
	for ( mprog = mob->mudprogs; mprog; mprog = mprog_next )
	{
	    mprog_next = mprog->next;
	    STRFREE( mprog->arglist );
	    STRFREE( mprog->comlist );
	    DISPOSE( mprog );
	}
	mob->count	 = 0;	   mob->killed		= 0;
	mob->sex	 = 0;	   mob->level	        = 0;
	mob->act	 = 0;	   mob->affected_by	= 0;
	mob->alignment	 = 0;	   mob->mobthac0	= 0;
	mob->ac		 = 0;	   mob->hitnodice	= 0;
	mob->hitsizedice = 0;	   mob->hitplus		= 0;
	mob->damnodice	 = 0;	   mob->damsizedice	= 0;
	mob->damplus	 = 0;	   mob->gold		= 0;
	mob->position	 = 0; 
	mob->defposition = 0;	   mob->height		= 0;
	mob->weight	 = 0;
}

extern int top_reset;

/*
 * Remove all resets from an area				-Thoric
 */
void clean_resets( AREA_DATA *tarea )
{
    RESET_DATA *pReset, *pReset_next;

    for ( pReset = tarea->first_reset; pReset; pReset = pReset_next )
    {
	pReset_next = pReset->next;
	DISPOSE( pReset );
	--top_reset;
    }
    tarea->first_reset	= NULL;
    tarea->last_reset	= NULL;
}

/* no more silliness */
void name_stamp_stats( CHAR_DATA *ch )
{
}

/*
 * "Fix" a character's stats					-Thoric
 */
void fix_char( CHAR_DATA *ch )
{
    AFFECT_DATA *aff;
    OBJ_DATA *carry[MAX_LEVEL*200];
    OBJ_DATA *obj;
    int x, ncarry;

    de_equip_char( ch );

    ncarry = 0;
    while ( (obj=ch->first_carrying) != NULL )
    {
	carry[ncarry++]  = obj;
	obj_from_char( obj );
    }

    for ( aff = ch->first_affect; aff; aff = aff->next )
	affect_modify( ch, aff, FALSE );

    ch->affected_by	= race_table[ch->race]->affected;
    ch->resistant       = race_table[ch->race]->resist;
    ch->susceptible     = race_table[ch->race]->suscept;
    ch->immune          = race_table[ch->race]->immune;
    ch->mental_state	= 0;
    ch->hit		= UMAX( 1, ch->hit  );
    ch->mana		= UMAX( 1, ch->mana );
    ch->move		= UMAX( 1, ch->move );
    ch->armor		= 100;
    ch->mod_str		= 0;
    ch->mod_dex		= 0;
    ch->mod_wis		= 0;
    ch->mod_int		= 0;
    ch->mod_con		= 0;
    ch->mod_cha		= 0;
    ch->mod_lck		= 0;
    ch->damroll		= 0;
    ch->hitroll		= 0;
    ch->alignment	= URANGE( -1000, ch->alignment, 1000 );
    ch->saving_breath	= 0;
    ch->saving_wand	= 0;
    ch->saving_para_petri = 0;
    ch->saving_spell_staff = 0;
    ch->saving_poison_death = 0;
    if(!ch->mount && IS_SET(ch->act, ACT_MOUNTED) )
       REMOVE_BIT(ch->act, ACT_MOUNTED );

    ch->carry_weight	= 0;
    ch->carry_number	= 0;
    fix_known_languages( ch );

    for ( aff = ch->first_affect; aff; aff = aff->next )
	affect_modify( ch, aff, TRUE );

    for ( x = 0; x < ncarry; x++ )
	obj_to_char( carry[x], ch );
    re_equip_char( ch );
}


/*
 * Show an affect verbosely to a character			-Thoric
 */
void showaffect( CHAR_DATA *ch, AFFECT_DATA *paf )
{
	char buf[MAX_STRING_LENGTH];
	int x;

	if ( !paf )
	{
	    bug( "showaffect: NULL paf", 0 );
	    return;
	}
	if ( paf->location != APPLY_NONE && paf->modifier != 0 )
	{
	    switch( paf->location )
	    {
	      default:
		sprintf( buf, "Affects %s by %d.\n\r",
		  affect_loc_name( paf->location ), paf->modifier );
		break;
	      case APPLY_AFFECT:
		sprintf( buf, "Affects %s by",
		  affect_loc_name( paf->location ) );
		for ( x = 0; x < 32 ; x++ )
		if ( IS_SET( paf->modifier, 1 << x ) )
		{
		  strcat( buf, " " );
		  strcat( buf, a_flags[x] );
		}
		strcat( buf, "\n\r" );
		break;
	      case APPLY_WEAPONSPELL:
	      case APPLY_WEARSPELL:
	      case APPLY_REMOVESPELL:
		sprintf( buf, "Casts spell '%s'\n\r",
			IS_VALID_SN(paf->modifier) ? skill_table[paf->modifier]->name
						   : "unknown" );
		break;
              case APPLY_ITEM_SKILL:
                sprintf( buf, "Adds skill '%s'\n\r",
                        IS_VALID_SN(paf->modifier) ? skill_table[paf->modifier]->name 
                                                   : "unknown" );
                break;
	      case APPLY_RESISTANT:
	      case APPLY_IMMUNE:
	      case APPLY_SUSCEPTIBLE:
		sprintf( buf, "Affects %s by",
		  affect_loc_name( paf->location ) );
		for ( x = 0; x < 32 ; x++ )
		if ( IS_SET( paf->modifier, 1 << x ) )
		{
		  strcat( buf, " " );
		  strcat( buf, ris_flags[x] );
		}
		strcat( buf, "\n\r" );
		break;
	    }
	    send_to_char( buf, ch );
	}
}

/*
 * Set the current global object to obj				-Thoric
 */
void set_cur_obj( OBJ_DATA *obj )
{
    cur_obj = obj->serial;
    cur_obj_extracted = FALSE;
    global_objcode = rNONE;
}

/*
 * Check the recently extracted object queue for obj		-Thoric
 */
bool obj_extracted( OBJ_DATA *obj )
{
    OBJ_DATA *cod;

    if ( !obj )
        return TRUE;

    if ( obj->serial == cur_obj
    &&   cur_obj_extracted )
	return TRUE;

    for (cod = extracted_obj_queue; cod; cod = cod->next )
	if ( obj == cod )
	     return TRUE;
    return FALSE;
}

/*
 * Stick obj onto extraction queue
 */
void queue_extracted_obj( OBJ_DATA *obj )
{
    ++cur_qobjs;
    obj->next = extracted_obj_queue;
    extracted_obj_queue = obj;
}

/* Stack explosions */
void queue_explosion( OBJ_DATA *obj )
{
   ROOM_INDEX_DATA *room;
   room = obj->in_room;
   obj_from_room( obj ); /* has to be done for continuity's sake */
   obj->in_room = room;
   UNLINK( obj, first_object, last_object, next, prev ); /* to remove errors */
   ++queued_explosives;
   obj->prev = NULL; /* this list only really goes one way. */
   obj->next = queued_bombs;
   queued_bombs = obj;
}

bool obj_detonated( OBJ_DATA *obj )
{
   OBJ_DATA *cod;

   if( !obj )
      return TRUE;
   if( obj == cur_explosion )
      return TRUE;
   if( obj_extracted( obj ) )
      return TRUE;
   for( cod = queued_bombs; cod; cod = cod->next )
      if( obj == cod )
         return TRUE;
   return FALSE;
}
   
void next_detonation()
{
   OBJ_DATA *obj;
   ROOM_INDEX_DATA *room;

   if( queued_explosives < 0 )
      queued_explosives = 0;
   if( !queued_explosives )
      return;
   if( obj_extracted( queued_bombs ) )
   {
      queued_explosives = 0;
      return;
   }
   obj = queued_bombs;
   queued_bombs = queued_bombs->next;
   queued_explosives--;
   room = obj->in_room;
   obj->in_room = NULL;
   LINK( obj, first_object, last_object, next, prev ); /* Re-establish the chain */
   obj_to_room( obj, room ); /* We removed it earlier to avoid multiple explosions */
   explode( obj );
}

/*
 * Clean out the extracted object queue
 */
void clean_obj_queue()
{
    OBJ_DATA *obj;

    while ( extracted_obj_queue )
    {
	obj = extracted_obj_queue;
	extracted_obj_queue = extracted_obj_queue->next;
	STRFREE( obj->name        );
	STRFREE( obj->description );
	STRFREE( obj->short_descr );
        if( obj->armed_by )
           STRFREE( obj->armed_by );
	DISPOSE( obj );
	--cur_qobjs;
    }
}

/*
 * Set the current global character to ch			-Thoric
 */
void set_cur_char( CHAR_DATA *ch )
{
    cur_char	   = ch;
    cur_char_died  = FALSE;
    cur_room	   = ch->in_room;
    global_retcode = rNONE;
}

/*
 * Check to see if ch died recently				-Thoric
 */
bool char_died( CHAR_DATA *ch )
{
    EXTRACT_CHAR_DATA *ccd;

    if ( ch == cur_char && cur_char_died )
	return TRUE;

    for (ccd = extracted_char_queue; ccd; ccd = ccd->next )
	if ( ccd->ch == ch )
	     return TRUE;
    return FALSE;
}

/*
 * Add ch to the queue of recently extracted characters		-Thoric
 */
void queue_extracted_char( CHAR_DATA *ch, bool extract )
{
    EXTRACT_CHAR_DATA *ccd;

    if ( !ch )
    {
	bug( "queue_extracted char: ch = NULL", 0 );
	return;
    }
    CREATE( ccd, EXTRACT_CHAR_DATA, 1 );
    ccd->ch			= ch;
    ccd->room			= ch->in_room;
    ccd->extract		= extract;
    if ( ch == cur_char )
      ccd->retcode		= global_retcode;
    else
      ccd->retcode		= rCHAR_DIED;
    ccd->next			= extracted_char_queue;
    extracted_char_queue	= ccd;
    cur_qchars++;
}

/*
 * clean out the extracted character queue
 */
void clean_char_queue()
{
    EXTRACT_CHAR_DATA *ccd;

    for ( ccd = extracted_char_queue; ccd; ccd = extracted_char_queue )
    {
	extracted_char_queue = ccd->next;
	if ( ccd->extract )
	  free_char( ccd->ch );
	DISPOSE( ccd );
	--cur_qchars;
    }
}

/*
 * Add a timer to ch						-Thoric
 * Support for "call back" time delayed commands
 */
void add_timer( CHAR_DATA *ch, sh_int type, sh_int count, DO_FUN *fun, int value )
{
    TIMER *timer;

    for ( timer = ch->first_timer; timer; timer = timer->next )
	if ( timer->type == type )
	{
	   timer->count  = count;
	   timer->do_fun = fun;
	   timer->value	 = value;
	   break;
	}	
    if ( !timer )
    {
	CREATE( timer, TIMER, 1 );
	timer->count	= count;
	timer->type	= type;
	timer->do_fun	= fun;
	timer->value	= value;
	LINK( timer, ch->first_timer, ch->last_timer, next, prev );
    }
}

TIMER *get_timerptr( CHAR_DATA *ch, sh_int type )
{
    TIMER *timer;

    for ( timer = ch->first_timer; timer; timer = timer->next )
      if ( timer->type == type )
        return timer;
    return NULL;
}

sh_int get_timer( CHAR_DATA *ch, sh_int type )
{
    TIMER *timer;

    if ( (timer = get_timerptr( ch, type )) != NULL )
      return timer->count;
    else
      return 0;
}

void extract_timer( CHAR_DATA *ch, TIMER *timer )
{
    if ( !timer )
    {
	bug( "extract_timer: NULL timer", 0 );
	return;
    }

    UNLINK( timer, ch->first_timer, ch->last_timer, next, prev );
    DISPOSE( timer );
    return;
}

void remove_timer( CHAR_DATA *ch, sh_int type )
{
    TIMER *timer;

    for ( timer = ch->first_timer; timer; timer = timer->next )
       if ( timer->type == type )
         break;

    if ( timer )
      extract_timer( ch, timer );
}

bool in_soft_range( CHAR_DATA *ch, AREA_DATA *tarea )
{
  if ( IS_IMMORTAL(ch) )
    return TRUE;
  else
  if ( IS_NPC(ch) )
    return TRUE;
  else
  if ( ch->top_level >= tarea->low_soft_range || ch->top_level <= tarea->hi_soft_range )
    return TRUE;
  else
    return FALSE;
}

bool in_hard_range( CHAR_DATA *ch, AREA_DATA *tarea )
{
  if ( IS_IMMORTAL(ch) )
    return TRUE;
  else
  if ( IS_NPC(ch) )
    return TRUE;
  else
  if ( ch->top_level >= tarea->low_hard_range && ch->top_level <= tarea->hi_hard_range )
    return TRUE;
  else
    return FALSE;
}


/*
 * Scryn, standard luck check 2/2/96
 */
bool chance( CHAR_DATA *ch, sh_int percent ) 
{
    sh_int ms, es;
    if (!ch)
    {
	bug("Chance: null ch!", 0);
	return FALSE;
    }
   /* Changed to be only penalties for negative mental states;
    * also added in effect of emotional states.
    * -Lajos
    */
    ms = 0 - ((int) (abs(ch->mental_state)/10) );
    es = 0 - ((int) (abs(ch->emotional_state)/10) );
    if ( (number_percent() - get_curr_lck(ch) + 15 - ms - es) <= percent )
       return TRUE;
    else
       return FALSE;
}

/* Call chance but influence percent via attribute -Lajos */
bool chance_attrib( CHAR_DATA *ch, sh_int percent, sh_int attrib )
{
  sh_int new_percent = percent;

  if (!ch)
  {
    bug("Chance: null ch!", 0);
    return FALSE;
  }

  switch( attrib )
  {
  default: break;
  case ATTRIBUTE_LCK:  new_percent -= get_curr_lck(ch)/2;  break;
  case ATTRIBUTE_STR:  new_percent -= get_curr_str(ch)/2;  break; 
  case ATTRIBUTE_INT:  new_percent -= get_curr_int(ch)/2;  break;
  case ATTRIBUTE_DEX:  new_percent -= get_curr_dex(ch)/2;  break;
  case ATTRIBUTE_CON:  new_percent -= get_curr_con(ch)/2;  break;
  case ATTRIBUTE_CHA:  new_percent -= get_curr_cha(ch)/2;  break;
  case ATTRIBUTE_FRC:  new_percent -= get_curr_frc(ch)/2;  break;
  }
  return chance( ch, new_percent );
}


/*
 * Make a simple clone of an object (no extras...yet)		-Thoric
 */
OBJ_DATA *clone_object( OBJ_DATA *obj )
{
    OBJ_DATA *clone;

    CREATE( clone, OBJ_DATA, 1 );
    clone->pIndexData	= obj->pIndexData;
    clone->name		= QUICKLINK( obj->name );
    clone->short_descr	= QUICKLINK( obj->short_descr );
    clone->description	= QUICKLINK( obj->description );
    clone->action_desc	= QUICKLINK( obj->action_desc );
    clone->item_type	= obj->item_type;
    clone->extra_flags	= obj->extra_flags;
    clone->magic_flags	= obj->magic_flags;
    clone->wear_flags	= obj->wear_flags;
    clone->wear_loc	= obj->wear_loc;
    clone->weight	= obj->weight;
    clone->cost		= obj->cost;
    clone->level	= obj->level;
    clone->timer	= obj->timer;
    clone->value[0]	= obj->value[0];
    clone->value[1]	= obj->value[1];
    clone->value[2]	= obj->value[2];
    clone->value[3]	= obj->value[3];
    clone->value[4]	= obj->value[4];
    clone->value[5]	= obj->value[5];
    clone->count	= 1;
    ++obj->pIndexData->count;
    ++numobjsloaded;
    ++physicalobjects;
    cur_obj_serial = UMAX((cur_obj_serial + 1 ) & (BV30-1), 1);
    clone->serial = clone->pIndexData->serial = cur_obj_serial;
    LINK( clone, first_object, last_object, next, prev );
    return clone;
}

/*
 * If possible group obj2 into obj1				-Thoric
 * This code, along with clone_object, obj->count, and special support
 * for it implemented throughout handler.c and save.c should show improved
 * performance on MUDs with players that hoard tons of potions and scrolls
 * as this will allow them to be grouped together both in memory, and in
 * the player files.
 */
OBJ_DATA *group_object( OBJ_DATA *obj1, OBJ_DATA *obj2 )
{
    if ( !obj1 || !obj2 )
	return NULL;
    if ( obj1 == obj2 )
	return obj1;

    if ( obj1->pIndexData == obj2->pIndexData
/*
    &&	!obj1->pIndexData->mudprogs
    &&  !obj2->pIndexData->mudprogs
*/
    &&   QUICKMATCH( obj1->name,	obj2->name )
    &&   QUICKMATCH( obj1->short_descr,	obj2->short_descr )
    &&   QUICKMATCH( obj1->description,	obj2->description )
    &&   QUICKMATCH( obj1->action_desc,	obj2->action_desc )
    &&   obj1->item_type	== obj2->item_type
    &&   obj1->extra_flags	== obj2->extra_flags
    &&   obj1->magic_flags	== obj2->magic_flags
    &&   obj1->wear_flags	== obj2->wear_flags
    &&   obj1->wear_loc		== obj2->wear_loc
    &&	 obj1->weight		== obj2->weight
    &&	 obj1->cost		== obj2->cost
    &&   obj1->level		== obj2->level
    &&   obj1->timer		== obj2->timer
    &&	 obj1->value[0]		== obj2->value[0]
    &&	 obj1->value[1]		== obj2->value[1]
    &&	 obj1->value[2]		== obj2->value[2]
    &&	 obj1->value[3]		== obj2->value[3]
    &&	 obj1->value[4]		== obj2->value[4]
    &&	 obj1->value[5]		== obj2->value[5]
    &&	!obj1->first_extradesc  && !obj2->first_extradesc
    &&  !obj1->first_affect	&& !obj2->first_affect
    &&  !obj1->first_content	&& !obj2->first_content )
    {
	obj1->count += obj2->count;
	obj1->pIndexData->count += obj2->count;	/* to be decremented in */
	numobjsloaded += obj2->count;		/* extract_obj */
	extract_obj( obj2 );
	return obj1;
    }
    return obj2;
}

/*
 * Split off a grouped object					-Thoric
 * decreased obj's count to num, and creates a new object containing the rest
 */
void split_obj( OBJ_DATA *obj, int num )
{
    int count;
    OBJ_DATA *rest;

    if (!obj)
        return;

    count =obj->count;
    
    if ( count <= num || num == 0 )
      return;

    rest = clone_object(obj);
    --obj->pIndexData->count;	/* since clone_object() ups this value */
    --numobjsloaded;
    rest->count = obj->count - num;
    obj->count = num;

    if ( obj->carried_by )
    {
	LINK( rest, obj->carried_by->first_carrying,
		   obj->carried_by->last_carrying,
		   next_content, prev_content );
	rest->carried_by	 	= obj->carried_by;
	rest->in_room	 		= NULL;
	rest->in_obj	 		= NULL;
    }
    else
    if ( obj->in_room )
    {
	LINK( rest, obj->in_room->first_content, obj->in_room->last_content,
		    next_content, prev_content );
	rest->carried_by	 	= NULL;
	rest->in_room	 		= obj->in_room;
	rest->in_obj	 		= NULL;
    }
    else
    if ( obj->in_obj )
    {
	LINK( rest, obj->in_obj->first_content, obj->in_obj->last_content,
		    next_content, prev_content );
	rest->in_obj			 = obj->in_obj;
	rest->in_room			 = NULL;
	rest->carried_by		 = NULL;
    }
}

void separate_obj( OBJ_DATA *obj )
{
    split_obj( obj, 1 );
}

/*
 * Empty an obj's contents... optionally into another obj, or a room
 */
bool empty_obj( OBJ_DATA *obj, OBJ_DATA *destobj, ROOM_INDEX_DATA *destroom )
{
    OBJ_DATA *otmp, *otmp_next;
    CHAR_DATA *ch = obj->carried_by;
    bool movedsome = FALSE;

    if ( !obj )
    {
	bug( "empty_obj: NULL obj", 0 );
	return FALSE;
    }
    if ( destobj || (!destroom && !ch && (destobj = obj->in_obj) != NULL) )
    {
	for ( otmp = obj->first_content; otmp; otmp = otmp_next )
	{
	    otmp_next = otmp->next_content;
	    if ( destobj->item_type == ITEM_CONTAINER
	    &&   get_obj_weight( otmp ) + get_obj_weight( destobj )
		 > destobj->value[0] )
		continue;
	    obj_from_obj( otmp );
	    obj_to_obj( otmp, destobj );
	    movedsome = TRUE;
	}
	return movedsome;
    }
    if ( destroom || (!ch && (destroom = obj->in_room) != NULL) )
    {
	for ( otmp = obj->first_content; otmp; otmp = otmp_next )
	{
	    otmp_next = otmp->next_content;
	    if ( ch && (otmp->pIndexData->progtypes & DROP_PROG) && otmp->count > 1 ) 
	    {
		separate_obj( otmp );
		obj_from_obj( otmp );
		if ( !otmp_next )
		  otmp_next = obj->first_content;
	    }
	    else
		obj_from_obj( otmp );
	    otmp = obj_to_room( otmp, destroom );
	    if ( ch )
	    {
		oprog_drop_trigger( ch, otmp );		/* mudprogs */
		if ( char_died(ch) )
		  ch = NULL;
	    }
	    movedsome = TRUE;
	}
	return movedsome;
    }
    if ( ch )
    {
	for ( otmp = obj->first_content; otmp; otmp = otmp_next )
	{
	    otmp_next = otmp->next_content;
	    obj_from_obj( otmp );
	    obj_to_char( otmp, ch );
	    movedsome = TRUE;
	}
	return movedsome;
    }
    bug( "empty_obj: could not determine a destination for vnum %d",
	obj->pIndexData->vnum );
    return FALSE;
}

/*
 * Improve mental state						-Thoric
 */
void better_mental_state( CHAR_DATA *ch, int mod )
{
    int c = URANGE( 0, abs(mod), 20 );
    int con = get_curr_con(ch);

    c += number_percent() < con ? 1 : 0;

    if ( ch->mental_state < 0 )
	ch->mental_state = URANGE( -100, ch->mental_state + c, 0 );
    else
    if ( ch->mental_state > 0 )
	ch->mental_state = URANGE( 0, ch->mental_state - c, 100 );
}

/*
 * Deteriorate mental state					-Thoric
 */
void worsen_mental_state( CHAR_DATA *ch, int mod )
{
    int c   = URANGE( 0, abs(mod), 20 );
    int con = get_curr_con(ch);


    c -= number_percent() < con ? 1 : 0;

    if ( c < 1 )
	return;

    if ( ch->mental_state < 0 )
	ch->mental_state = URANGE( -100, ch->mental_state - c, 100 );
    else
    if ( ch->mental_state > 0 )
	ch->mental_state = URANGE( -100, ch->mental_state + c, 100 );
    else
	ch->mental_state -= c;
}


/*
 * Add gold to an area's economy				-Thoric
 */
void boost_economy( AREA_DATA *tarea, int gold )
{
    while ( gold >= 1000000000 )
    {
	++tarea->high_economy;
	gold -= 1000000000;
    }
    tarea->low_economy += gold;
    while ( tarea->low_economy >= 1000000000 )
    {
	++tarea->high_economy;
	tarea->low_economy -= 1000000000;
    }
    tarea->high_economy = URANGE(0, tarea->high_economy, 2000000000 );
    tarea->low_economy = URANGE(0, tarea->low_economy, 2000000000 );
}

/*
 * Take gold from an area's economy				-Thoric
 */
void lower_economy( AREA_DATA *tarea, int gold )
{
    while ( gold >= 1000000000 )
    {
	tarea->high_economy -= 1;
	gold -= 1000000000;
    }
    tarea->low_economy -= gold;
    while ( tarea->low_economy < 0 )
    {
	tarea->high_economy -=1;
	tarea->low_economy += 1000000000;
    }
    tarea->high_economy = URANGE(0, tarea->high_economy, 2000000000 );
    tarea->low_economy  = URANGE(0, tarea->low_economy,  2000000000 );
}

/*
 * Check to see if economy has at least this much gold		   -Thoric
 */
bool economy_has( AREA_DATA *tarea, int gold )
{
    int hasgold = ((tarea->high_economy > 0) ? 1 : 0) * 1000000000
		+ tarea->low_economy;

    if ( hasgold >= gold )
	return TRUE;
    return FALSE;
}

/*
 * Used in db.c when resetting a mob into an area		    -Thoric
 * Makes sure mob doesn't get more than 10% of that area's gold,
 * and reduces area economy by the amount of gold given to the mob
 */
void economize_mobgold( CHAR_DATA *mob )
{
    int gold;
    AREA_DATA *tarea;

    /* make sure it isn't way too much */
    mob->gold = UMIN( mob->gold, mob->top_level * mob->top_level * 400 );
    if ( !mob->in_room )
	return;
    tarea = mob->in_room->area;

    gold = ((tarea->high_economy > 0) ? 1 : 0) * 1000000000 + tarea->low_economy;
    mob->gold = URANGE( 0, mob->gold, gold / 10 );
    if ( mob->gold )
	lower_economy( tarea, mob->gold );
}


/*
 * Add another notch on that there belt... ;)
 * Keep track of the last so many kills by vnum			-Thoric
 */
void add_kill( CHAR_DATA *ch, CHAR_DATA *mob )
{
    int x;
    int vnum;
    sh_int track;

    if ( IS_NPC(ch) )
	return;

    if ( !IS_NPC(mob) )
	return;

    vnum = mob->pIndexData->vnum;
    track = URANGE( 2, ((ch->skill_level[COMBAT_ABILITY]+3) * MAX_KILLTRACK)/LEVEL_AVATAR, MAX_KILLTRACK );
    for ( x = 0; x < track; x++ )
	if ( ch->pcdata->killed[x].vnum == vnum )
	{
	    if ( ch->pcdata->killed[x].count < 50 )
		++ch->pcdata->killed[x].count;
	    return;
	}
	else
	if ( ch->pcdata->killed[x].vnum == 0 )
	    break;
    memmove( (char *) ch->pcdata->killed+sizeof(KILLED_DATA),
		ch->pcdata->killed, (track-1) * sizeof(KILLED_DATA) );
    ch->pcdata->killed[0].vnum  = vnum;
    ch->pcdata->killed[0].count = 1;
    if ( track < MAX_KILLTRACK )
	ch->pcdata->killed[track].vnum = 0;
}

/*
 * Return how many times this player has killed this mob	-Thoric
 * Only keeps track of so many (MAX_KILLTRACK), and keeps track by vnum
 */
int times_killed( CHAR_DATA *ch, CHAR_DATA *mob )
{
    int x;
    int vnum;
    sh_int track;

    if ( IS_NPC(ch) )
	return 0;

    if ( !IS_NPC(mob) )
	return 0;

    vnum = mob->pIndexData->vnum;
    track = URANGE( 2, ((ch->skill_level[COMBAT_ABILITY]+3) * MAX_KILLTRACK)/LEVEL_AVATAR, MAX_KILLTRACK );
    for ( x = 0; x < track; x++ )
	if ( ch->pcdata->killed[x].vnum == vnum )
	    return ch->pcdata->killed[x].count;
	else
	if ( ch->pcdata->killed[x].vnum == 0 )
	    break;
    return 0;
}

/* For Buggy AgEs -Arcturus*/
void do_reset_age( CHAR_DATA *ch, char *argument )
{
    CHAR_DATA *victim;
    char arg[MAX_INPUT_LENGTH];

    argument = one_argument( argument, arg );
    if ( arg[0] == '\0' )
    {
        send_to_char( "Reset who?\n\r", ch );
        return;
    }
    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
        send_to_char( "They aren't here.\n\r", ch );
        return;
    }
    if ( (!IS_NPC(victim)
    && ( get_trust( ch ) < 103 || get_trust( ch ) < get_trust( victim ) )))
    {
        send_to_char( "You failed.\n\r", ch );
        return;
    }
    victim->pcdata->birthday.year = time_info.year;
    victim->pcdata->birthday.month = time_info.month;
    victim->pcdata->birthday.day = time_info.day;
    victim->pcdata->age = 17;
    send_to_char("Ok.\n\r", ch);
    send_to_char("Your age has been reset. You feel very youthful.\n\r", victim);
    return;
}

/*Arcturus CoDe */
bool checkletter(char s)
{
   if(isspace(s) || (s == '-'))
      return TRUE;
   return FALSE;
}

void bookcap(char *s1)
{
   int x;
   if(s1[0] != '\0')
     s1[0] = UPPER(s1[0]);
   else
     return;
   for(x = 0; x < MAX_INPUT_LENGTH; x++)
   {
     if(s1[x+1] == '\0')
       return;
     if(checkletter(s1[x]))
     {
       if(!checkletter(s1[x+1]))
         s1[x+1] = UPPER(s1[x+1]);
     }
     else
     {
       if(!checkletter(s1[x+1]))
         s1[x+1] = LOWER(s1[x+1]);
     }
   }
}
   
/* Punctuate an integer-By Lajos*/
char *punct_int( const int value )
{
   char buf[MAX_STRING_LENGTH];
   char backward_buf[MAX_STRING_LENGTH]; /* Number is recorded backwards */
   int counter;
   sh_int rate;
   int length = 0;

   counter = abs(value);
   rate = 3;

   do
   {
     if(rate == 0 )
     {
        rate = 3;
        backward_buf[length++] = ',';
     }
     backward_buf[length++] = counter % 10 + '0';
     rate--;
   }
   while( (counter /= 10) > 0);

   if( value < 0 )
      backward_buf[length++] = '-';

   backward_buf[length] = '\0';
   for( counter = 0; counter < length; counter++ ) /* Re-record the number forward */
      buf[counter] = backward_buf[length-1-counter];
   buf[counter] = '\0';
   return STRALLOC(buf);
}

void stop_watching( CHAR_DATA *ch )
{

    char buf[MAX_STRING_LENGTH];

    if( !ch )
       return;
    if( !ch->watching )
       return;

    if( ch->watching->name )
       sprintf( buf, "You stop watching %s.\n\r", ch->watching->name );
    else
       sprintf( buf, "You stop watching that room.\n\r");
   
    ch_printf( ch, buf ); 
/*
    act( AT_ACTION, buf, ch, NULL, NULL, TO_CHAR );
 */
    UNLINK( ch, ch->watching->first_watcher, ch->watching->last_watcher,
                next_watcher, prev_watcher );

    ch->watching     = NULL;
    ch->next_watcher = NULL;
    ch->prev_watcher = NULL;

}

void start_watching( CHAR_DATA *ch, ROOM_INDEX_DATA *room )
{
   char buf[MAX_STRING_LENGTH];

   if( ch->in_room == room )
      return;
   if( !room )
      return;
   if( room->name )
      sprintf( buf, "You start watching %s.", room->name );
   else
      sprintf( buf, "You start watching that room.");
   act( AT_ACTION, buf, ch, NULL, NULL, TO_CHAR );

   LINK( ch, room->first_watcher, room->last_watcher, next_watcher, prev_watcher );
   ch->watching = room;
   return;
}
