/***************************************************************************
*                           STAR WARS REALITY 1.0                          *
*--------------------------------------------------------------------------*
* Star Wars Reality Code Additions and changes from the Smaug Code         *
* copyright (c) 1997 by Sean Cooper                                        *
* -------------------------------------------------------------------------*
* Starwars and Starwars Names copyright(c) Lucasfilm Ltd.                  *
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
*		   New Star Wars Skills Unit    			   *   
****************************************************************************/

#include <math.h> 
#include <sys/types.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "mud.h"

ch_ret  one_hit             args( ( CHAR_DATA *ch, CHAR_DATA *victim, int dt ) );
ROOM_INDEX_DATA *generate_exit( ROOM_INDEX_DATA *in_room, EXIT_DATA **pexit );
CHAR_DATA *get_char_room_mp( CHAR_DATA *ch, char *argument );
CHAR_DATA * get_random_victim( CHAR_DATA *ch );
ch_ret noparry_damage( CHAR_DATA *ch, CHAR_DATA *victim, int dam, int dt);

bool uses_ammo( OBJ_DATA *wield );
bool can_reload(OBJ_DATA *weapon, OBJ_DATA *ammo);
void reload_message(CHAR_DATA *ch, OBJ_DATA *weapon);
void load_weapon(CHAR_DATA *ch, OBJ_DATA *weapon, OBJ_DATA *ammo);
void unload_message(CHAR_DATA *ch, OBJ_DATA *weapon);
sh_int get_weapon_sn( char *name );
bool is_melee_weapon( int weapontype );
int throwing_mastery_skill( int weapontype );
int get_weapon_family( OBJ_DATA *obj );
bool parryable_weapon( OBJ_DATA *weapon );
int check_reflexes( CHAR_DATA *ch );
void improve_reflexes( CHAR_DATA *ch, bool success );

extern int      top_affect;
extern bool     dual_flip;

/* from engineering.c */
extern void show_weapon_components( WEAPON_DATA *weapon, CHAR_DATA *ch );

void do_mine( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    char logbuf[MAX_INPUT_LENGTH];
    OBJ_DATA *obj;
    bool shovel;
    sh_int move;

   if( IS_NPC(ch) )
   {
      send_to_char("No mobs!", ch);
      return;
   }

   if ( !knows_skill(ch, gsn_mine) )
   {
      ch_printf( ch, "You have no idea how to do that.\n\r" );
      return;
    }

    one_argument( argument, arg );

    if ( arg[0] == '\0' )
    {    
        send_to_char( "And what will you mine the room with?\n\r", ch );
        return;
    }
    
    if ( ms_find_obj(ch) )
        return;
 
    shovel = FALSE;
    for ( obj = ch->first_carrying; obj; obj = obj->next_content )
      if ( obj->item_type == ITEM_SHOVEL )
      {
	  shovel = TRUE;
	  break;
      }

    obj = get_obj_list_rev( ch, arg, ch->in_room->last_content );
    if ( !obj )
    {
        send_to_char( "You don't see on here.\n\r", ch );
        return;
    }

    separate_obj(obj);

    if ( obj->item_type != ITEM_LANDMINE )
    {
	act( AT_PLAIN, "That's not a landmine!", ch, obj, 0, TO_CHAR );
        return;
    }

    if ( !CAN_WEAR(obj, ITEM_TAKE) )
    {
	act( AT_PLAIN, "You cannot bury $p.", ch, obj, 0, TO_CHAR );
        return;
    }
  
    switch( ch->in_room->sector_type )
    {
	case SECT_INSIDE:
	    send_to_char( "The floor is too hard to dig through.\n\r", ch );
	    return;
	case SECT_WATER_SWIM:
	case SECT_WATER_NOSWIM:
	case SECT_UNDERWATER:
	    send_to_char( "You cannot bury a mine in the water.\n\r", ch );
	    return;
	case SECT_AIR:
	    send_to_char( "What?  Bury a mine in the air?!\n\r", ch );
	    return;
    }

    if ( obj->weight > (UMAX(5, (can_carry_w(ch) / 10)))
    &&  !shovel )
    {
	send_to_char( "You'd need a shovel to bury something that big.\n\r", ch );
	return;
    }
    
    move = (obj->weight * 50 * (shovel ? 1 : 5)) / UMAX(1, can_carry_w(ch));
    move = URANGE( 2, move, 1000 );
    if ( move > ch->move )
    {
	send_to_char( "You don't have the energy to bury something of that size.\n\r", ch );
	return;
    }
    ch->move -= move;
    
    SET_BIT( obj->extra_flags, ITEM_BURRIED );
    WAIT_STATE( ch, URANGE( 10, move / 2, 100 ) );
    if( obj->armed_by )   
       STRFREE ( obj->armed_by ); 
    obj->armed_by = STRALLOC ( ch->name );
    obj->value[5] = 1;
    ch_printf( ch, "You arm and bury %s.\n\r", obj->short_descr );
    act( AT_PLAIN, "$n arms and buries $p.", ch, obj, NULL, TO_ROOM );


    sprintf ( logbuf, "%s has laid a mine in room %d", ch->name, ch->in_room->vnum );
    log_string (logbuf);
    learn_from_success( ch, gsn_mine );
    
    return;
}

void do_snipe( CHAR_DATA *ch, char *argument )
{
   OBJ_DATA        * wield;
   char              arg[MAX_INPUT_LENGTH];  
   char              arg2[MAX_INPUT_LENGTH];
   sh_int            dir, dist;
   sh_int            max_dist = 3;
   EXIT_DATA       * pexit;
   ROOM_INDEX_DATA * was_in_room;
   ROOM_INDEX_DATA * to_room;
   ROOM_INDEX_DATA * watched;
   CHAR_DATA       * victim;
   int               chance;
   ch_ret	     dummy;
   char              buf[MAX_STRING_LENGTH];
   bool              pfound = FALSE;
   bool              watching = FALSE;
   int sn, type, ammo;

   if( ch->watching )
   {
      watched = ch->watching;
      watching = TRUE;
   }

   if ( ch->subclass == SUBCLASS_SNIPER)
	max_dist = 10;
   
   if ( IS_SET( ch->in_room->room_flags, ROOM_SAFE ) )
    {
	set_char_color( AT_MAGIC, ch );
	send_to_char( "You'll have to do that elsewhere.\n\r", ch );
	return;
    }
     
   if ( get_eq_char( ch, WEAR_DUAL_WIELD ) != NULL )
   {
         send_to_char( "You can't do that while wielding two weapons.",ch );
         return;
   }
    
   wield = get_eq_char( ch, WEAR_WIELD );
   if( wield && wield->item_type == ITEM_WEAPON && wield->value[3] >= 0 && wield->value[3] < top_weapon )
   {
      sn = wield->value[3];
      type = weapons_table[sn]->type;
      if( type != FWEAPON_BLASTER && type != FWEAPON_SLUGTHROWER && type != FWEAPON_BOWCASTER && type != FWEAPON_FLECHETTE )
      {
         send_to_char( "You don't seem to be holding a projectile weapon.",ch );
         return;
      }
   }
   else
   {
      send_to_char( "You don't seem to be holding a projectile weapon.",ch );
      return;
   }
   switch( type ) 
   {
   case FWEAPON_BLASTER: 
        switch( wield->blaster_setting )
        {
        case BLASTER_FULL:
            ammo = 5;
            break;
        case BLASTER_HIGH:
            ammo = 4;
            break;
        case BLASTER_NORMAL:
            ammo = 3;
            break;
        case BLASTER_STUN:
            ammo = 3;
            break;
        case BLASTER_HALF:
            ammo = 2;
            break;
        case BLASTER_LOW:
            ammo = 1;
            break;
        }
        break;
   default:
           ammo = 1;
           break;
   }
   if(  wield->value[4] < ammo )
   {
      send_to_char( "Your weapon isn't sufficiently loaded to snipe.\n\r", ch);
      return;
   }
   if( type == FWEAPON_FLECHETTE )
      max_dist = 1;
   argument = one_argument( argument, arg );
   argument = one_argument( argument, arg2 );
   
   if ( ( dir = get_door( arg ) ) == -1 || arg2[0] == '\0' )
   {
     send_to_char( "Usage: snipe <dir> <target>\n\r", ch );
     return;
   }
 
   if ( ( pexit = get_exit( ch->in_room, dir ) ) == NULL )
   {
     send_to_char( "Are you expecting to fire through a wall!?\n\r", ch );
     return;
   }

  if ( IS_SET( pexit->exit_info, EX_CLOSED ) )
   {
     send_to_char( "Are you expecting to fire through a door!?\n\r", ch );
     return;
   }

   was_in_room = ch->in_room;
   
   for ( dist = 0; dist <= max_dist; dist++ )   
   {
     if ( IS_SET( pexit->exit_info, EX_CLOSED ) )
        break; 
     
     if ( !pexit->to_room )
        break;
     
    to_room = NULL;
    if ( pexit->distance > 1 )
       to_room = generate_exit( ch->in_room , &pexit );
    
    if ( to_room == NULL )
       to_room = pexit->to_room;
    
     char_from_room( ch );
     char_to_room( ch, to_room );    
     

     if ( IS_NPC(ch) && ( victim = get_char_room_mp( ch, arg2 ) ) != NULL )
     {
        pfound = TRUE;
        break;
     }
     else if ( !IS_NPC(ch) && ( victim = get_char_room( ch, arg2 ) ) != NULL )
     {
        pfound = TRUE;
        break;
     }


     if ( ( pexit = get_exit( ch->in_room, dir ) ) == NULL )
        break;
            
   }
   
   char_from_room( ch );
   char_to_room( ch, was_in_room );    
       
   if ( !pfound )
   {
       ch_printf( ch, "You don't see that person to the %s!\n\r", dir_name[dir] );
       char_from_room( ch );
       char_to_room( ch, was_in_room );    
       return;
   }
   
    if ( victim == ch )
    {
	send_to_char( "Shoot yourself ... really?\n\r", ch );
	return;
    }
    
    if ( IS_SET( victim->in_room->room_flags, ROOM_SAFE ) )
    {
	set_char_color( AT_MAGIC, ch );
	send_to_char( "You can't shoot them there.\n\r", ch );
	return;
    }
 
    if ( is_safe( ch, victim ) )
	return;
    
    if ( ch->position == POS_FIGHTING )
    {
	send_to_char( "You do the best you can!\n\r", ch );
	return;
    }
        
    chance = get_skill_percent(ch, gsn_snipe); 
    if( IS_SET( weapons_table[sn]->flags, WEAPON_AUTOMATIC ) )
       chance -= 20;
    if( type == FWEAPON_FLECHETTE )
       chance -= 20;
    if( IS_SET( weapons_table[sn]->flags, WEAPON_SNIPER ) || ch->sniperweapon > 0 )
       chance += 20;
    
    switch ( dir )
    {
        case 0:
        case 1:
           dir += 2;
           break;
        case 2:
        case 3:
           dir -= 2;
           break;
        case 4:
        case 7:
           dir += 1;
           break;
        case 5:
        case 8:
           dir -= 1;
           break;
        case 6:
           dir += 3;
           break;
        case 9:
           dir -=3;
           break;
    }
    
    char_from_room( ch );
    char_to_room( ch, victim->in_room );    
                
    if ( number_percent() < chance )
    {                         
	if (ch->subclass != SUBCLASS_SNIPER )
        {
            sprintf( buf , "A shot fires at you from the %s." , dir_name[dir] );
            act( AT_ACTION, buf , victim, NULL, ch, TO_CHAR );      
            act( AT_ACTION, "You fire at $N.", ch, NULL, victim, TO_CHAR );         
            sprintf( buf, "A shot fires at $N from the %s." , dir_name[dir] );
            act( AT_ACTION, buf, ch, NULL, victim, TO_NOTVICT );  
            one_hit( ch, victim, TYPE_UNDEFINED );  
        }
        else
        {
           chance = 5 + IS_AFFECTED( ch, AFF_SCRYING ) ? 5 : 0;
           if( (IS_SET( weapons_table[sn]->flags, WEAPON_SNIPER ) || ch->sniperweapon > 0 )
           &&  number_percent() <= chance )
	   { 
		act( AT_ACTION, "You whisper, one shot, one kill as you line up $N with your scope.",ch,NULL,victim,TO_CHAR);
		if (!IS_IMMORTAL(victim))
			raw_kill(ch, victim);
		else
			dummy = damage(ch, victim, 32700, gsn_snipe);
                char_from_room( ch );
                char_to_room( ch, was_in_room );
                if( watching )
                   start_watching( ch, watched );
		return;
          }
          sprintf( buf , "A flurry of shots fire at you from the %s." , dir_name[dir] );
          act( AT_ACTION, buf , victim, NULL, ch, TO_CHAR );      
          act( AT_ACTION, "You squeeze three shots off at $N.", ch, NULL, victim, TO_CHAR );         
          sprintf( buf, "A trio of shots fires at $N from the %s." , dir_name[dir] );
          act( AT_ACTION, buf, ch, NULL, victim, TO_NOTVICT );  
                                                   
          one_hit( ch, victim, TYPE_UNDEFINED );  
          one_hit( ch, victim, TYPE_UNDEFINED );  
          one_hit( ch, victim, TYPE_UNDEFINED );  
       }      
       if ( char_died(ch) ) 
          return;
          
       stop_fighting( ch , TRUE );
       learn_from_success( ch, gsn_snipe );              
    }
    else
    {
       act( AT_ACTION, "You fire at $N but don't even come close.", ch, NULL, victim, TO_CHAR );         
       sprintf( buf, "A shot fired from the %s barely misses you." , dir_name[dir] );
       act( AT_ACTION, buf, ch, NULL, victim, TO_ROOM );  
       learn_from_failure( ch, gsn_snipe );
    }
            
    char_from_room( ch );
    char_to_room( ch, was_in_room );    
    if( watching )
       start_watching( ch, watched );     
    WAIT_STATE( ch, PULSE_VIOLENCE );
   if ( IS_NPC( victim ) && !char_died(victim) )
   {
      if ( IS_SET( victim->act , ACT_SENTINEL ) )
      {
         victim->was_sentinel = victim->in_room;
         REMOVE_BIT( victim->act, ACT_SENTINEL );
      }
      start_hating( victim , ch );
      start_hunting( victim, ch );
   } 
}

/* syntax throw <obj> [direction] [target] */

void do_throw( CHAR_DATA *ch, char *argument )
{
   OBJ_DATA        * obj;
   OBJ_DATA        * tmpobj;
   char              arg[MAX_INPUT_LENGTH];  
   char              arg2[MAX_INPUT_LENGTH];
   char              arg3[MAX_INPUT_LENGTH];
   sh_int            dir;
   sh_int            orig_dir;
   EXIT_DATA       * pexit;
   ROOM_INDEX_DATA * was_in_room;
   ROOM_INDEX_DATA * to_room;
   CHAR_DATA       * victim;
   char              buf[MAX_STRING_LENGTH];
   bool              safe = FALSE;
   bool              melee_weapon = FALSE;
   int               weapon_type = FWEAPON_NONE;
   int               dam = 0;
   int deadeye_bonus;
   int weapon_bonus;
   int bonus_sn = -1;
   int telekinetic_throwing = 0;
   int num_throws = 1;

   argument = one_argument( argument, arg );
   argument = one_argument( argument, arg2 );
   argument = one_argument( argument, arg3 );
   
   was_in_room = ch->in_room;
      
   if ( arg[0] == '\0' )
   {
     send_to_char( "Usage: throw <object> [direction] [target]\n\r", ch );
     return;
   }

     
   obj = get_eq_char( ch, WEAR_MISSILE_WIELD );
   if ( !obj || !nifty_is_name( arg, obj->name ) )
      obj = get_eq_char( ch, WEAR_HOLD );
      if ( !obj || !nifty_is_name( arg, obj->name ) )
          obj = get_eq_char( ch, WEAR_WIELD );
          if ( !obj || !nifty_is_name( arg, obj->name ) )
              obj = get_eq_char( ch, WEAR_DUAL_WIELD );
              if ( !obj || !nifty_is_name( arg, obj->name ) )
   if ( !obj || !nifty_is_name_prefix( arg, obj->name ) )
      obj = get_eq_char( ch, WEAR_HOLD );
      if ( !obj || !nifty_is_name_prefix( arg, obj->name ) )
          obj = get_eq_char( ch, WEAR_WIELD );
          if ( !obj || !nifty_is_name_prefix( arg, obj->name ) )
              obj = get_eq_char( ch, WEAR_DUAL_WIELD );
              if ( !obj || !nifty_is_name_prefix( arg, obj->name ) )
   {
         ch_printf( ch, "You don't seem to be holding or wielding %s.\n\r", arg );
         return;
   }  

    if ( IS_OBJ_STAT(obj, ITEM_NOREMOVE) || IS_OBJ_STAT(obj, ITEM_NODROP) )
    {
	act( AT_PLAIN, "You can't throw $p.", ch, obj, NULL, TO_CHAR );
	return;
    }

   separate_obj( obj );
   /* Default to who they are fighting */
   if ( ch->position == POS_FIGHTING && arg2[0] == '\0' && !char_died( ch->fighting->who ) ) 
       victim = who_fighting( ch );
   else /* If they have a target, find it */
       victim = get_char_room( ch, arg2 );

   /* We don't have a victim so find a direction */
   if ( victim == NULL && ( dir = get_door( arg2 ) ) != -1 )
   {
      if ( ( pexit = get_exit( ch->in_room, dir ) ) == NULL )
      {
         send_to_char( "Are you expecting to throw it through a wall!?\n\r", ch );
         return;
      }

      if ( IS_SET( pexit->exit_info, EX_CLOSED ) )
      {
          send_to_char( "Are you expecting to throw it through a door!?\n\r", ch );
          return;
      }
      
      orig_dir = dir;
      switch ( dir )
      {
        case 0:
        case 1:
           dir += 2;
           break;
        case 2:
        case 3:
           dir -= 2;
           break;
        case 4:
        case 7:
           dir += 1;
           break;
        case 5:
        case 8:
           dir -= 1;
           break;
        case 6:
           dir += 3;
           break;
        case 9:
           dir -=3;
           break;
      }

      to_room = NULL;
      if ( pexit->distance > 1 )
       to_room = generate_exit( ch->in_room , &pexit );
    
      if ( to_room == NULL )
       to_room = pexit->to_room;
    

      safe = IS_SET( ch->in_room->room_flags, ROOM_SAFE ) ? TRUE
                                                          : FALSE;
      char_from_room( ch );
      char_to_room( ch, to_room );    
     
      victim = get_char_room( ch, arg3 );
      /* This seems unlikely as we used arg2 to find the direction. -Lajos
      if( !victim )
         victim = get_char_room( ch, arg2 );
       */

      /* We got a victim! Let's run some checks */
      if ( victim )
      { 
        if ( safe || is_safe( ch, victim ))
   	{
           char_from_room( ch );
           char_to_room( ch, was_in_room );
           set_char_color( AT_MAGIC, ch );
           send_to_char( "You'll have to do that elsewhere.\n\r", ch );
           return;
        }

 /* Is this all really necessary again? -Lajos
        char_from_room( ch );
        char_to_room( ch, was_in_room );    
        to_room = NULL;
        if ( pexit->distance > 1 )
           to_room = generate_exit( ch->in_room , &pexit );
    
        if ( to_room == NULL )
           to_room = pexit->to_room;
        char_from_room( ch );
        char_to_room( ch, to_room );    
  */
        sprintf( buf , "Someone throws $p at you from the %s." , dir_name[dir] );
        act( AT_ACTION, buf , ch, obj, victim, TO_VICT );      
        act( AT_ACTION, "You throw $p at $N.", ch, obj, victim, TO_CHAR ); 
        sprintf( buf, "$p is thrown at $N from the %s." , dir_name[dir] );
        act( AT_ACTION, buf, ch, obj, victim, TO_NOTVICT );  
      }
      else
      {   
         ch_printf( ch, "You throw %s %s.\n\r", obj->short_descr , dir_name[get_dir( arg2 )] );
         sprintf( buf, "$p is thrown from the %s." ,  dir_name[dir] );
         act( AT_ACTION, buf, ch, obj, NULL, TO_ROOM );  
      }
      /* Might seem tedious but the messages need to work. */
      char_from_room( ch );
      char_to_room( ch, was_in_room );
      sprintf( buf, "$n throws $p to the %s.", dir_name[orig_dir] );
      act( AT_ACTION, buf, ch, obj, NULL, TO_ROOM );
      char_from_room( ch );
      char_to_room( ch, to_room );    
   }
   else
     to_room = ch->in_room;

   if ( ch->in_room != was_in_room )
   { 
     char_from_room( ch );
     char_to_room( ch, was_in_room );    
   }
   else 
   {   /* Messages are already handled by this point for other rooms. */
       if( !victim )
       {
          act( AT_ACTION, "$n throws $p at the floor.", ch, obj, NULL, TO_ROOM );
          act( AT_ACTION, "You throw $p at the floor.", ch, obj, NULL, TO_CHAR );
       }
       else
       {
          act( AT_ACTION, "You throw $p at $N.", ch, obj, victim, TO_CHAR );
          act( AT_ACTION, "$n throws $p at $N.", ch, obj, victim, TO_NOTVICT );
          act( AT_ACTION, "$n throws $p at you.", ch, obj, victim, TO_VICT );    
       }
   }   

   bonus_sn = -1;
   weapon_bonus = 0;
   weapon_type = get_weapon_family( obj );
   bonus_sn = throwing_mastery_skill( weapon_type );
   melee_weapon = is_melee_weapon( weapon_type );

   if( melee_weapon )
   {
      if( IS_SET( weapons_table[obj->value[3]]->flags, WEAPON_DOUBLE_THROW ) )
          num_throws = 2;
      if( IS_SET( weapons_table[obj->value[3]]->flags, WEAPON_TRIPLE_THROW ) )
          num_throws = 3;
   }

   if( IS_VALID_SN(bonus_sn) )
   {
       weapon_bonus  = IS_NPC(ch) ? 0
                                  : get_skill_percent(ch, bonus_sn);
   }

   tmpobj = NULL;
   if ( obj == get_eq_char( ch, WEAR_WIELD )
   && ( tmpobj = get_eq_char( ch, WEAR_DUAL_WIELD)) != NULL )
       tmpobj->wear_loc = WEAR_WIELD;
  
   if( victim )
   {
       WAIT_STATE( ch, skill_table[gsn_throw]->beats );
       if ( IS_NPC(ch) || number_percent( ) < ( get_skill_percent(ch, gsn_throw) + weapon_bonus/20) )
       {
         learn_from_success( ch, gsn_throw );

         for( ; num_throws > 0; num_throws-- )
         {
            /* Weight Damage */
            dam = number_range( obj->weight*2, (obj->weight*2+ch->perm_str) );

            /* Okay if it is a melee weapon, which is what all that was for, then we add damage based on the weapon */
            if( melee_weapon )
            {
                dam += number_range( obj->value[1], obj->value[2] );
                dam += GET_DAMROLL(ch);
            }
           
            deadeye_bonus = IS_NPC(ch) ? 0
                                       : get_skill_percent(ch, gsn_deadeye);

            if( weapon_bonus ) /* Weapon throwing bonus */
            {
                dam *= ( 1 + weapon_bonus / 100 );
                learn_from_success( ch, bonus_sn );
            }
            if( deadeye_bonus )
            {
                dam *= ( 1 + deadeye_bonus / 100 );
                learn_from_success( ch, gsn_deadeye );
            }

            if( !IS_VALID_SN( bonus_sn ) || get_skill_percent(ch, bonus_sn) <= 0 )
                global_retcode = damage( ch, victim, dam, gsn_throw );
            else
                global_retcode = damage( ch, victim, dam, bonus_sn );
            if( global_retcode != rNONE )
                num_throws = 0;
         }

         /* Dart Throwing by Lajos */
         if( obj->item_type == ITEM_DART && global_retcode == rNONE )
         {
            int chance;
            chance = get_skill_percent(ch, gsn_dart_throwing);
            chance -= 40;
            chance = URANGE( 10, chance, 60 );
            if( deadeye_bonus ) 
                chance += deadeye_bonus/10+5; /* They've got real sharp eyes, so give them a bonus. */

            if( IS_AFFECTED( ch, AFF_SCRYING ) ) /* Here are some pretty darn sharp eyes too */
                chance += 5;

            if( number_percent() < chance )
            {
                if( !IS_DROID( victim ) )
                {
                   act( AT_ACTION, "$p lands squarely in $N's flesh.", ch, obj, victim, TO_CHAR );
                   act( AT_ACTION, "$p lands squarely in $N's flesh and compacts itself.", ch, obj, victim, TO_NOTVICT ); 
                   act( AT_ACTION, "$p lands squarely in your flesh, and releases its contents.", ch, obj, victim, TO_VICT );

                   if( obj->value[1] > 0 && IS_VALID_MEDICINE( obj->value[0] ) )
                      global_retcode = obj_cast_spell( obj->value[0] + TYPE_MEDICINE, obj->value[1], ch, victim, NULL );
                   if( global_retcode == rNONE && obj->value[2] > 0 && IS_VALID_MEDICINE( obj->value[2] ) )
                      global_retcode = obj_cast_spell( obj->value[2] + TYPE_MEDICINE, obj->value[3], ch, victim, NULL );
                }
                else
                {
                   act( AT_ACTION, "$p sticks to $N, but has no effect.", ch, obj, victim, TO_CHAR );
                   act( AT_ACTION, "$p sticks to $N without effect.", ch, obj, victim, TO_NOTVICT );
                   act( AT_ACTION, "$p sticks itself into you, but the contents have no effect.", ch, obj, victim, TO_VICT );
                }
                learn_from_success( ch, gsn_dart_throwing );
            }
            else
            {
               act( AT_ACTION, "$p hits $N, but the needle doesn't catch.", ch, obj, victim, TO_CHAR );
               act( AT_ACTION, "$p bounces off of $N", ch, obj, victim, TO_NOTVICT );
               act( AT_ACTION, "$p bounces off of you.", ch, obj, victim, TO_VICT );
               learn_from_failure( ch, gsn_dart_throwing );
            }
         }
       }
       else
       {
         learn_from_failure( ch, gsn_throw );
         global_retcode = damage( ch, victim, 0, gsn_throw );
       }
       if ( IS_NPC( victim ) && !char_died ( victim) )
       {
          if ( IS_SET( victim->act , ACT_SENTINEL ) )
          {
             victim->was_sentinel = victim->in_room;
             REMOVE_BIT( victim->act, ACT_SENTINEL );
          }
          start_hating( victim , ch );
          start_hunting( victim, ch );
      }   
   }

   telekinetic_throwing = IS_NPC(ch) ? 0
                                     : get_skill_percent( ch, gsn_telekinetic_throwing); 
   if(  !melee_weapon || telekinetic_throwing == 0 
    || ch->mana < skill_table[gsn_telekinetic_throwing]->min_mana )
   {
      unequip_char( ch, obj );
      separate_obj( obj );
      obj_from_char( obj );
      obj = obj_to_room( obj, to_room );
   }
   else
   {
      ch->mana = UMAX( 0, ch->mana - skill_table[gsn_telekinetic_throwing]->min_mana );
      if( number_percent() > telekinetic_throwing )
      {
          unequip_char( ch, obj );
          separate_obj( obj );
          obj_from_char( obj );
          obj = obj_to_room( obj, to_room );
          learn_from_failure(ch, gsn_telekinetic_throwing );
          if ( ch && skill_table[gsn_telekinetic_throwing]->miss_room && skill_table[gsn_telekinetic_throwing]->miss_room[0] != '\0' )
              act( AT_ACTION, skill_table[gsn_telekinetic_throwing]->miss_room, ch, obj, NULL, TO_NOTVICT );
          else
              act( AT_ACTION, "$n extends $s hand as if to pull $p back but it continues to fly away.", ch, obj, NULL, TO_NOTVICT );
          if ( ch && skill_table[gsn_telekinetic_throwing]->miss_char && skill_table[gsn_telekinetic_throwing]->miss_char[0] != '\0' )
              act( AT_ACTION, skill_table[gsn_telekinetic_throwing]->miss_char, ch, obj, NULL, TO_CHAR );
          else
              act( AT_ACTION, "Your grasp of $p falters and it flies away from you.", ch, obj, NULL, TO_CHAR );
      }
      else
      {
         if( tmpobj && tmpobj->wear_loc == WEAR_WIELD )
             tmpobj->wear_loc = WEAR_DUAL_WIELD; /* the original weapon never left our hand. */
         if ( ch && skill_table[gsn_telekinetic_throwing]->hit_room && skill_table[gsn_telekinetic_throwing]->hit_room[0] != '\0' )
             act( AT_ACTION, skill_table[gsn_telekinetic_throwing]->hit_room, ch, obj, NULL, TO_NOTVICT );
         else
             act( AT_ACTION, "$n extends $s hand and $p flies right back into it.", ch, obj, NULL, TO_NOTVICT );
         if ( skill_table[gsn_telekinetic_throwing]->hit_char && skill_table[gsn_telekinetic_throwing]->hit_char[0] != '\0' )
             act( AT_ACTION, skill_table[gsn_telekinetic_throwing]->hit_char, ch, obj, NULL, TO_CHAR );
         else
             act( AT_ACTION, "You extend your hand and $p flies right back into it.", ch, obj, NULL, TO_CHAR );
         learn_from_success( ch, gsn_telekinetic_throwing );
      }
   }

   if ( obj->item_type != ITEM_GRENADE )
   {
       if( weapon_bonus == 0 )
           damage_obj( obj );
       else
       {
          if( number_percent() > weapon_bonus )
              damage_obj( obj );
       }

   }
   else
   {
      if( (IS_SET( obj->value[4], TRIGGER_SENSITIVE ) || IS_SET( obj->value[4], TRIGGER_KILLJOY ) )
      && obj->value[5] == 1 )
         explode( obj );
   }
   return;                                   
}

void do_slice( CHAR_DATA *ch, char *argument )
{   
    CHAR_DATA *victim;
    char arg1 [MAX_INPUT_LENGTH];
    OBJ_DATA *obj;
    int type, sn;

    if ( IS_NPC(ch) )
	return;

    if ( ch->subclass != SUBCLASS_BLADEMASTER )
    {
      send_to_char( "Only Swordsmen can execute a proper slice attack!!\n\r" , ch );
      return;
    }

    argument = one_argument( argument, arg1 );

    if ( arg1[0] == '\0' )
    {
	send_to_char( "Slice whom?\n\r", ch );
        return;
    }

    if ( ( victim = get_char_room( ch, arg1 ) ) == NULL )
    {
      send_to_char( "They aren't here.\n\r", ch );
      return;
    }
   
    if ( victim == ch )
    {
      send_to_char( "That's pointless.\n\r", ch );
      return;
    }

    if ( IS_SET( ch->in_room->room_flags, ROOM_SAFE ) )
    {
      set_char_color( AT_MAGIC, ch );
      send_to_char( "This isn't a good place to do that.\n\r", ch );
      return;
    }

    if ( ch->position <= POS_SLEEPING )
    {
      send_to_char( "In your dreams or what?\n\r" , ch );
      return;
    }

    if( (obj = get_eq_char(ch, WEAR_WIELD)) == NULL)
    {
       send_to_char("With what weapon?\n\r", ch);
       return;
    }
    else
    {
       if( obj->item_type == ITEM_WEAPON && obj->value[3] >= 0 && obj->value[3] < top_weapon )
       {
          sn = obj->value[3];
          type = weapons_table[sn]->type;
       }
       else
          type = -1;
       if(type != FWEAPON_SWORD && type != FWEAPON_LIGHTSABER )
       {
          send_to_char("You can only slice with a lightsaber or a sword.\n\r", ch);
          return;
       }
    }
    global_retcode = one_hit( ch, victim, gsn_slice );
    WAIT_STATE(ch, PULSE_VIOLENCE);
    return; 
}


void do_spray( CHAR_DATA *ch, char *argument )
{
   OBJ_DATA        * wield;
   OBJ_DATA        * dual_wield;
   char              arg[MAX_INPUT_LENGTH];
   char              arg2[MAX_INPUT_LENGTH];
   sh_int            dir;
   EXIT_DATA       * pexit;
   ROOM_INDEX_DATA * was_in_room;
   ROOM_INDEX_DATA * to_room;
   CHAR_DATA       * victim;
   int               chance;
   char              buf[MAX_STRING_LENGTH];
   bool              pfound = FALSE;
   bool              has_dual = FALSE;
   bool              has_wield = FALSE;
   bool              had_wield = FALSE;
   bool              had_dual = FALSE;
   int sn_wield, type_wield;
   int sn_dual,  type_dual;
   bool ammo_wield;
   bool ammo_dual;

   int rounds = 0;
   
   if ( IS_SET( ch->in_room->room_flags, ROOM_SAFE ) )
   {
        set_char_color( AT_MAGIC, ch );
        send_to_char( "You'll have to do that elsewhere.\n\r", ch );
        return;
   }

   wield = get_eq_char( ch, WEAR_WIELD );
   dual_wield = get_eq_char( ch, WEAR_DUAL_WIELD );

   if( wield != NULL && wield->item_type == ITEM_WEAPON )
   {
      sn_wield = wield->value[3];
      if( sn_wield >= 0 && sn_wield < top_weapon )
      {
         type_wield = weapons_table[sn_wield]->type;
         switch( type_wield )
         {
         default: break;
         case FWEAPON_SLUGTHROWER:
         case FWEAPON_BLASTER:
         case FWEAPON_BOWCASTER:
         case FWEAPON_FLECHETTE:
             if( IS_OBJ_STAT( wield, ITEM_AUTOMATIC) || IS_SET( weapons_table[sn_wield]->flags, WEAPON_AUTOMATIC ) )
             {
                has_wield = TRUE;
                ammo_wield = weapons_table[sn_wield]->requires_ammo;
             }
             break;
         }
      }
   }
   if ( dual_wield != NULL && dual_wield->item_type == ITEM_WEAPON )
   {
      sn_dual = dual_wield->value[3];
      if( sn_dual >= 0 && sn_dual < top_weapon )
      {
         type_dual = weapons_table[sn_dual]->type;
         switch( type_dual )
         {
         default: break;
         case FWEAPON_SLUGTHROWER:
         case FWEAPON_BLASTER:
         case FWEAPON_BOWCASTER:
         case FWEAPON_FLECHETTE:
             if( IS_OBJ_STAT( dual_wield, ITEM_AUTOMATIC) || IS_SET( weapons_table[sn_dual]->flags, WEAPON_AUTOMATIC ) )
             {
                has_dual = TRUE;
                ammo_dual = weapons_table[sn_dual]->requires_ammo;
             }
             break;
         }
      }
   }
   if( !has_wield && !has_dual )
   {
         send_to_char( "You don't seem to be holding an automatic weapon.",ch );
         return;
   }
   had_wield = has_wield;
   had_dual  = has_dual;

   if( has_wield && wield->value[4] < 1 && ammo_wield )
      has_wield = FALSE;
   if( has_dual && dual_wield->value[4] < 1 && ammo_dual )
      has_dual = FALSE;

   if( !( has_wield || has_dual ) )
   {
      if( had_wield )
         act( AT_ACTION, "$p doesn't appear to be loaded.", ch, wield, NULL, TO_CHAR );
      if( had_dual )
         act( AT_ACTION, "$p is depleted of ammo.", ch, dual_wield, NULL, TO_CHAR );
      return;
   }
   had_dual  = FALSE;
   had_wield = FALSE;
   argument = one_argument( argument, arg );
   argument = one_argument( argument, arg2 );

   if( (arg2[0] == '\0') || (rounds = atoi(arg2) <= 0) )
   {
     send_to_char( "Usage: spray <dir> <rounds>\n\r", ch );
     send_to_char( "Usage: spray <person> <rounds>\n\r", ch );
     return;
   }
   rounds = atoi(arg2);
   if ( ( dir = get_door( arg ) ) == -1  )
   {
     if( (victim = get_char_room( ch, arg) ) == NULL)
     {
        send_to_char( "Invalid targets selected.\n\r", ch );
        return;
     }
   }
   if( dir != -1 )
   { 
      if( has_wield && type_wield == FWEAPON_FLECHETTE ) 
          has_wield = FALSE;
      if( has_dual  && type_dual  == FWEAPON_FLECHETTE )
          has_dual  = FALSE;
      if( !( has_wield || has_dual ) )
      { 
         send_to_char( "You don't seem to be holding an automatic  weapon.\n\r", ch );
         return;
      }
   }

   chance = IS_NPC(ch) ? 100
          : get_skill_percent(ch, gsn_spray);
   chance = has_wield && has_dual ? chance / 2
                                  : chance;

   if( dir != -1 ) /* Spray a room */
   {
      sh_int prev_dir = dir;

      if ( ( pexit = get_exit( ch->in_room, dir ) ) == NULL )
      {
        send_to_char( "Are you expecting to fire through a wall!?\n\r", ch );
        return;
      }

      if ( IS_SET( pexit->exit_info, EX_CLOSED ) )
      {
        send_to_char( "Are you expecting to fire through a door!?\n\r", ch );
        return;
      }

      was_in_room = ch->in_room;

      to_room = NULL;
      if ( pexit->distance > 1 )
         to_room = generate_exit( ch->in_room , &pexit );

      if ( to_room == NULL )
         to_room = pexit->to_room;

      char_from_room( ch );
      char_to_room( ch, to_room );

      victim = get_random_victim( ch );
      if( victim )
         pfound = TRUE;

      char_from_room( ch );
      char_to_room( ch, was_in_room );

      if ( !pfound )
      {
         ch_printf( ch, "You don't see anybody to the %s!\n\r", dir_name[dir] );
         return;
      }

      if ( victim == ch )
      {
         send_to_char( "Shoot yourself ... really?\n\r", ch );
         return;
      }
  
      if ( IS_SET( victim->in_room->room_flags, ROOM_SAFE ) )
      {
         set_char_color( AT_MAGIC, ch );
         send_to_char( "You can't shoot them there.\n\r", ch );
         return;
      }

      if ( is_safe( ch, victim ) )
         return;

      if ( ch->position == POS_FIGHTING )
      {
         send_to_char( "You do the best you can!\n\r", ch );
         return;
      }

      switch ( dir )
      {
        case 0:
        case 1:
           dir += 2;
           break;
        case 2:
        case 3:
           dir -= 2;
           break;
        case 4:
        case 7:
           dir += 1;
           break;
        case 5:
        case 8:
           dir -= 1;
           break;
        case 6:
           dir += 3;
           break;
        case 9:
           dir -=3;
           break;
      }

      WAIT_STATE( ch, PULSE_VIOLENCE * 2);
      if( has_wield )
      {
         sprintf( buf, "$n points $p to the %s and squeezes the trigger.", dir_name[prev_dir] );
         act( AT_ACTION, buf, ch, wield, NULL, TO_ROOM );
         sprintf( buf, "You point $p to the %s and squeeze the trigger.", dir_name[prev_dir] );
         act( AT_ACTION, buf, ch, wield, NULL, TO_CHAR );
      }
      if( has_dual )
      {
         sprintf( buf, "$n points $p to the %s and squeezes the trigger.", dir_name[prev_dir] );
         act( AT_ACTION, buf, ch, dual_wield, NULL, TO_ROOM );
         sprintf( buf, "You point $p to the %s and squeeze the trigger.", dir_name[prev_dir] );
         act( AT_ACTION, buf, ch, dual_wield, NULL, TO_CHAR );
      }

      had_wield = has_wield;
      had_dual  = has_dual;

      char_from_room( ch );
      char_to_room( ch, victim->in_room );

      for( ; rounds > 0; rounds-- )
      {
         if( has_wield && wield->value[4] <= 0 && ammo_wield )
         {
            has_wield = FALSE;
            act( AT_ACTION, "$p clicks as you squeeze the trigger.", ch, wield, NULL, TO_CHAR );
         }
         if( has_dual && dual_wield->value[4] <= 0 && ammo_dual )
         {
            dual_wield = FALSE;
            act( AT_ACTION, "$p clicks as you squeeze the trigger.", ch, dual_wield, NULL, TO_CHAR );
         }
         if( !has_wield && !has_dual )
         { 
             rounds = 0;
             continue;
         }
         if( chance <= 0 ) /* At this point all shots are wasted. */
         {
            sprintf( buf, "A wild spray of automatic fire storms in from the %s.", dir_name[dir] );
            act( AT_ACTION, buf, ch, NULL, NULL, TO_ROOM );
            if( has_wield )
            {
               sprintf( buf, "You lose control of $p wasting %d rounds of ammunition.", 
                              rounds < wield->value[4] ? rounds
                                                       : wield->value[4] );
               act( AT_ACTION, buf, ch, wield, NULL, TO_CHAR );
               if( ammo_wield )
               {
                  wield->value[4] -= rounds;
                  if( wield->value[4] < 0 )
                  {
                     act( AT_ACTION, "$p clicks as you squeeze the trigger.", ch, wield, NULL, TO_CHAR );
                     wield->value[4] = 0;
                  }
               }
            }
            if( has_dual )
            {
               sprintf( buf, "You lose control of $p wasting %d rounds of ammunition.",
                              rounds < dual_wield->value[4] ? rounds
                                                            : dual_wield->value[4] );
               act( AT_ACTION, buf, ch, dual_wield, NULL, TO_CHAR );
               if( ammo_dual )
               {
                  dual_wield->value[4] -= rounds;
                  if( dual_wield->value[4] < 0 )
                  {
                     act( AT_ACTION, "$p clicks as you squeeze the trigger.", ch, dual_wield, NULL, TO_CHAR );
                     dual_wield->value[4] = 0;
                  }
               }
            }
            rounds = 0;
            learn_from_failure( ch, gsn_spray );
            continue;
         }
         if ( number_percent() < chance )
         {
            victim = get_random_victim( ch );
            if( victim == NULL ) /* No more people to spray, waste rounds. */
            {
               if( has_wield )
               {
                  act( AT_ACTION, "You can't find anyone in your range with $p.", ch, wield, NULL, TO_CHAR ); 
                  if( ammo_wield )
                  {
                     wield->value[4] -= rounds;
                     if( wield->value[4] < 0 )
                     {
                        act( AT_ACTION, "$p clicks wildly as you squeeze the trigger.", ch, wield, NULL, TO_CHAR );
                        wield->value[4] = 0;
                     }
                  }
               }
               if( has_dual )
               {
                  act( AT_ACTION, "You can't find anyone in range of $p.", ch, dual_wield, NULL, TO_CHAR );
                  if( ammo_dual )
                  {
                     dual_wield->value[4] -= rounds;
                     if( dual_wield->value[4] < 0 )
                     {
                        act( AT_ACTION, "$p clicks wildly as you squeeze the trigger.", ch, dual_wield, NULL, TO_CHAR );
                        dual_wield->value[4] = 0;
                     } 
                  }
               }
               rounds = 0;
               continue;
            }
            sprintf( buf,"A storm of shots sprays from the %s suddenly.", dir_name[dir] );
            act( AT_ACTION, buf, victim, NULL, ch, TO_CHAR );
            sprintf( buf, "A sweeping torrent of bullets spray from the %s at $N. ", dir_name[dir] );
            act( AT_ACTION, buf, ch, NULL, victim, TO_NOTVICT );

            if( has_wield && !char_died(victim) )
            {
               act( AT_ACTION, "You lock dead-onto $N and mercilessly spray $M with $p.", ch, wield, victim, TO_CHAR );
               dual_flip = FALSE;
               one_hit( ch, victim, TYPE_UNDEFINED );
            }
            if( has_dual  && !char_died(victim) )
            {
               act( AT_ACTION, "You raise your off-hand and spray an arch of shells at $N with $p.", ch, dual_wield, victim, TO_CHAR );
               dual_flip = TRUE;
               one_hit( ch, victim, TYPE_UNDEFINED );
            }
            learn_from_success( ch, gsn_spray );
            if ( IS_NPC( victim ) && !char_died(victim) )
            {
               if ( IS_SET( victim->act , ACT_SENTINEL ) )
               {
                  victim->was_sentinel = victim->in_room;
                  REMOVE_BIT( victim->act, ACT_SENTINEL );
               }
               start_hating( victim , ch );
               start_hunting( victim, ch );
            }
        }
        else
        {
            sprintf( buf, "A hellish spray of stray autofire cuts from the %s.", dir_name[dir] );
            act( AT_ACTION, buf, ch, NULL, NULL, TO_ROOM );        
            if( has_wield )
            {
               act( AT_ACTION, "The recoil slackens your grip, and $p goes wildly off-target.", ch, wield, NULL, TO_CHAR );
               if( ammo_wield )
               {
                  wield->value[4]--;
                  if( wield->value[4] <= 0 )
                     wield->value[4] = 0;
               }
            }
            if( has_dual )
            {
               act( AT_ACTION, "Your grip shakes as $p locks and goes wild with recoil.", ch, dual_wield, NULL, TO_CHAR );
               if( ammo_dual )
               {
                  dual_wield->value[4]--;
                  if( dual_wield->value[4] <= 0 )
                     dual_wield->value[4] = 0;
               }
            }
            learn_from_failure( ch, gsn_spray );
        }
        chance -= 10;
      }
      char_from_room( ch );
      char_to_room( ch, was_in_room );

      if( had_wield && !has_wield )
         act( AT_ACTION, "$p clicks madly as $n squeezes the trigger once.", ch, wield, NULL, TO_ROOM );
      if( had_dual && !has_dual )
         act( AT_ACTION, "$p clicks insanely as $n squeezes the trigger once.", ch, dual_wield, NULL, TO_ROOM );

   }
   else
   {
      WAIT_STATE( ch, PULSE_VIOLENCE );
      if( has_wield )
      {
         act( AT_ACTION, "$n levels $s $p at $N and squeezes the trigger.", ch, wield, victim, TO_NOTVICT );
         act( AT_ACTION, "$n smoothly swings $p at you and squeezes the trigger.", ch, wield, victim, TO_VICT );
         act( AT_ACTION, "You narrow your eyes and target $p at $N, clicking the trigger.", ch, wield, victim, TO_CHAR );
      }
      if( has_dual )
      {
         act( AT_ACTION, "$n extends $p towards $N and fires off a spray of bullets.", ch, dual_wield, victim, TO_NOTVICT );
         act( AT_ACTION, "$n turns $p at you and clicks in the trigger.", ch, dual_wield, victim, TO_VICT );
         act( AT_ACTION, "You turn $p to $N and spray $M to kill.", ch, dual_wield, victim, TO_CHAR );
      }
      for( ; rounds > 0; rounds--)
      {
         if( has_wield && ammo_wield && wield->value[4] <= 0 )
         {
            act( AT_ACTION, "$p clicks wildly, but does nothing.", ch, wield, victim, TO_CHAR );
            act( AT_ACTION, "$p clicks madly as $n fires an empty chamber.", ch, wield, victim, TO_ROOM );
            has_wield = FALSE;
         }
         if( has_dual && ammo_dual && dual_wield->value[4] <= 0 )
         {
            act( AT_ACTION, "$p does nothing but click wildly.", ch, dual_wield, victim, TO_CHAR );
            act( AT_ACTION, "$p clicks loudly as $n squeezes the trigger.", ch, dual_wield, victim, TO_ROOM );
            dual_wield = FALSE;
         }
         if( !has_wield && !has_dual )
         { 
            rounds = 0;
            continue;
         }
         if( char_died( victim ) )
         {
            if( has_wield )
            {
               act( AT_ACTION, "$n fires $p at $N's perforated corpse.", ch, wield, victim, TO_ROOM );
               act( AT_ACTION, "You fire $p at $N's perforated corpse.", ch, wield, victim, TO_CHAR );
               if( ammo_wield ) 
               {
                  wield->value[4] -= rounds;
                  if( wield->value[4] <= 0 )
                  {
                     act( AT_ACTION, "$p clicks as you squeeze the trigger.", ch, wield, victim, TO_CHAR );
                     act( AT_ACTION, "$p clicks as $n squeezes the trigger.", ch, wield, victim, TO_ROOM );
                     wield->value[4] = 0;
                  } 
               }
            }
            if( has_dual )
            {
               act( AT_ACTION, "$n fires $p at $N's perforated corpse.", ch, dual_wield, victim, TO_ROOM );
               act( AT_ACTION, "You fire $p at $N's perforated corpse.", ch, dual_wield, victim, TO_CHAR );
               if( ammo_dual )
               {
                  dual_wield->value[4] -= rounds;
                  if( dual_wield->value[4] < 0 )
                  {
                     act( AT_ACTION, "$p clicks as you squeeze the trigger.", ch, dual_wield, victim, TO_CHAR );
                     act( AT_ACTION, "$p clicks as $n squeezes the trigger.", ch, dual_wield, victim, TO_ROOM );
                     dual_wield->value[4] = 0;
                  }
               }
            }
            rounds = 0;
            continue;
         }
         if( chance <= 0 ) /* At this point all shots are wasted. */
         {   
            if( has_wield )
            {
               act( AT_ACTION, "$n loses control of $p and fires wildly.", ch, wield, victim, TO_ROOM );
               sprintf( buf, "You lose control of $p wasting %d rounds of ammunition.",
                              rounds < wield->value[4] ? rounds
                                                       : wield->value[4] );              
               act( AT_ACTION, buf, ch, wield, victim, TO_CHAR );
               if( ammo_wield )
               {
                  wield->value[4] -= rounds;
                  if( wield->value[4] < 0 )
                  {
                     act( AT_ACTION, "$p clicks as you squeeze the trigger.", ch, wield, victim, TO_CHAR );
                     act( AT_ACTION, "$p clicks as $n squeezes the trigger.", ch, wield, victim, TO_ROOM );
                     wield->value[4] = 0;
                  }
               }
            }
            if( has_dual )
            {
               act( AT_ACTION, "$n loses control of $p and fires wildly.", ch, dual_wield, victim, TO_ROOM );
               sprintf( buf, "You lose control of $p wasting %d rounds of ammunition.",
                              rounds < dual_wield->value[4] ? rounds
                                                            : dual_wield->value[4] );
               act( AT_ACTION, buf, ch, dual_wield, victim, TO_CHAR );
               if( ammo_dual )
               {
                  dual_wield->value[4] -= rounds;
                  if( dual_wield->value[4] < 0 )
                  {
                     act( AT_ACTION, "$p clicks as you squeeze the trigger.", ch, dual_wield, victim, TO_CHAR );
                     act( AT_ACTION, "$p clicks as $n squeezes the trigger.", ch, dual_wield, victim, TO_ROOM );
                     dual_wield->value[4] = 0;
                  }
               }
            }
            learn_from_failure( ch, gsn_spray );
            rounds = 0;
            continue;
         }
         if ( number_percent() < chance )
         {
            if( has_wield && !char_died( victim ) )
            {
               dual_flip = FALSE;
               one_hit( ch, victim, TYPE_UNDEFINED );
            }
            if( has_dual  && !char_died( victim ) )
            {
               dual_flip = TRUE;
               one_hit( ch, victim, TYPE_UNDEFINED );
            }
            learn_from_success( ch, gsn_spray );
            
            if ( IS_NPC( victim ) && !char_died(victim) )
            {
               if ( IS_SET( victim->act , ACT_SENTINEL ) )
               {
                  victim->was_sentinel = victim->in_room;
                  REMOVE_BIT( victim->act, ACT_SENTINEL );
               }
               start_hating( victim , ch );
               start_hunting( victim, ch );
            }
         }
         else
         {
            if( number_percent() > chance ) /* Double failure, pick a random new victim */
            {
               CHAR_DATA *temp_vict = victim;
               victim = get_random_victim(ch);
               if( victim != NULL )
               {
                  if( has_wield && !char_died( victim ) )
                  {
                     dual_flip = FALSE;
                     one_hit( ch, victim, TYPE_UNDEFINED );
                  }
                  if( has_dual  && !char_died( victim ) )
                  {
                     dual_flip = TRUE; 
                     one_hit( ch, victim, TYPE_UNDEFINED );
                  }
                  if ( IS_NPC( victim ) && !char_died(victim) )
                  {
                     if ( IS_SET( victim->act , ACT_SENTINEL ) )
                     {
                         victim->was_sentinel = victim->in_room;
                         REMOVE_BIT( victim->act, ACT_SENTINEL );
                     }
                     start_hating( victim , ch );
                     start_hunting( victim, ch );
                  }
               }
               victim = temp_vict;
            }
            else
            {
               if( has_wield )
               {
                  act( AT_ACTION, "$n fires a shot from $p that goes wild.", ch, wield, victim, TO_ROOM );
                  act( AT_ACTION, "You fire a shot from $p that goes wild.", ch, wield, victim, TO_CHAR );
                  if( ammo_wield )
                  {
                     wield->value[4]--;
                     if( wield->value[4] <= 0 )
                     {
                        act( AT_ACTION, "$p clicks as you squeeze the trigger.", ch, wield, victim, TO_CHAR );
                        act( AT_ACTION, "$p clicks as $n squeezes the trigger.", ch, wield, victim, TO_ROOM );
                        wield->value[4] = 0;
                     }
                  }
               }
               if( has_dual )
               {
                  act( AT_ACTION, "$n fires a shot from $p that goes wild.", ch, dual_wield, victim, TO_ROOM );
                  act( AT_ACTION, "You fire a shot from $p that goes wild.", ch, dual_wield, victim, TO_CHAR );
                  if( ammo_dual )
                  {
                     dual_wield->value[4]--;
                     if( dual_wield->value[4] <= 0 )
                     {
                        act( AT_ACTION, "$p clicks as you squeeze the trigger.", ch, dual_wield, victim, TO_CHAR );
                        act( AT_ACTION, "$p clicks as $n squeezes the trigger.", ch, dual_wield, victim, TO_ROOM );
                        dual_wield->value[4] = 0;
                     }
                  }
               }
            }
            learn_from_failure( ch, gsn_spray );
         }
         chance -= 10;
      }
   }
}


CHAR_DATA * get_random_victim( CHAR_DATA *ch )
{
   CHAR_DATA *victim = NULL;
   CHAR_DATA *temp;

   /* If there is only the ch, exit here to avoid infinite loop. */
   if( ch->in_room->first_person == ch && ch->in_room->last_person == ch )
      return NULL; 
 
   while ( victim == NULL )
   {
      for ( temp = ch->in_room->first_person; temp; temp = temp->next_in_room )
      {
         if( ch == temp )
            continue;
 
         if ( number_percent() > 50 )
         {
            victim = temp;
            temp = NULL;
            break;
         }
      }
   }
   return victim;
}

/* List the weapon types that you have skill assignments for, or basically, the generic
 * weapons. Like the sword, and the blaster.
 */
void do_weaponfamilies( CHAR_DATA *ch, char *argument )
{
   int sn;
   for( sn = WEAPON_NONE; sn < FWEAPON_MAX; sn++ )
     ch_printf( ch, "&w&zSN&w: %2d &w&zFamily Name&w: %-20s\n\r", sn, weapon_type[sn] );
   return;
}

/* BURP, find a weapon by name.
 * -Arcturus
 */
WEAPON_DATA *get_weapon( char *name )
{
   int loop;
   for(loop = 0; loop < top_weapon; loop++)
   {
      if(!str_cmp(weapons_table[loop]->name, name ) )
         return weapons_table[loop];
   }
   return NULL;
}

WEAPON_DATA *get_weapon_by_sn( int sn )
{
   if( sn < 0 || sn >= top_weapon )
       return NULL;

   if( top_weapon > sn )
   {
      if( weapons_table[sn] )
         return weapons_table[sn];
   }
   return NULL;
}

/* Find a weapon by name, but return the SN.
 * -Arcturus
 */
sh_int get_weapon_sn( char *name )
{
   int loop;
   for(loop = 0; loop < top_weapon; loop++)
   {
      if(!str_cmp(weapons_table[loop]->name, name ) )
         return loop;
   }
   return -1;
}

int get_weapon_family( OBJ_DATA *obj )
{
   if( obj->item_type != ITEM_WEAPON )
       return -1;

   if( obj->value[3] >= 0 && obj->value[3] < top_weapon )
       return weapons_table[obj->value[3]]->type;
   return -1;
}
       
int throwing_mastery_skill( int weapontype )
{
    int bonus_sn;
    switch( weapontype )
    {
    default:
        bonus_sn = -1;
        break;
    case FWEAPON_AXE:
        bonus_sn = gsn_axe_throwing;
        break;
    case FWEAPON_BLADE:
        bonus_sn = gsn_dagger_throwing;
        break;
    case FWEAPON_SPEAR:
        bonus_sn = gsn_spear_throwing;
        break;
    case FWEAPON_LIGHTSABER:
        bonus_sn = gsn_saber_throwing;
        break;
    case FWEAPON_WHIP:
        bonus_sn = gsn_entangling_throw;
        break;
    }
    return bonus_sn;
}

bool is_melee_weapon( int weapontype )
{
   bool melee_weapon = FALSE;

   switch( weapontype )
   {
   default:
   case FWEAPON_NONE:
   case FWEAPON_BLUDGEON:
   case FWEAPON_SWORD:
   case FWEAPON_IMPROVISED:
   case FWEAPON_AXE:
   case FWEAPON_BLADE:
   case FWEAPON_SPEAR:
   case FWEAPON_LIGHTSABER:
   case FWEAPON_WHIP:
       melee_weapon = TRUE;
       break;
   case -1:
   case FWEAPON_SLUGTHROWER:
   case FWEAPON_BLASTER:
   case FWEAPON_FLAMETHROWER:
   case FWEAPON_BOWCASTER:
       melee_weapon = FALSE;
       break;
   }
   return melee_weapon;
}

bool parryable_weapon( OBJ_DATA *weapon )
{
   int type;
   bool ammo = FALSE;
   bool can_parry = FALSE;

   if( weapon->item_type != ITEM_WEAPON )
       return FALSE;

   type = get_weapon_family( weapon );

   if( type == -1 )
       return FALSE;

   ammo = weapons_table[weapon->value[3]]->requires_ammo;

   if( is_melee_weapon( type ) ) /* Can parry with any melee weapon */
   {
       can_parry = TRUE;
       if( type == FWEAPON_LIGHTSABER && ammo && weapon->value[4] < 1 ) /* A lightsaber without a blade. */
           can_parry = FALSE;
       if( type == FWEAPON_WHIP )
           can_parry = FALSE;
   }
   return can_parry;
}

void do_weapons( CHAR_DATA *ch, char *argument )
{
   int sn;
   int x;
   int damtype;
   char buf[MAX_INPUT_LENGTH];
   bool list = TRUE;
   WEAPON_DATA * weapon;
   char arg1[MAX_INPUT_LENGTH];
   char arg2[MAX_INPUT_LENGTH];
   char arg3[MAX_INPUT_LENGTH];
   int low, high;

   low = high = 0;

   argument = one_argument( argument, arg1 );
   argument = one_argument( argument, arg2 );
   argument = one_argument( argument, arg3 );

   if( arg1 && arg1[0] != '\0' )
   {
      if( is_number( arg1 ) )
      {
         if( (weapon = get_weapon_by_sn( atoi(arg1) )) != NULL )
             list = FALSE;
      }
      else if( (weapon = get_weapon( arg1 )) != NULL)
         list = FALSE;
   }
   if( list )
   {
      for( sn = 0; sn < top_weapon; sn++)
      {
        ch_printf(ch, "&w&zSN&w: &B%2d &w&zAttacks&w:&B %3d &w&zWeapon Name&w: &B%s\n\r", weapons_table[sn]->sn,
           weapons_table[sn]->top_weapon_msg, weapons_table[sn]->name );
      }
      return;
   }
   else
   {
     if( arg2 && is_number(arg2) )
     {
        low = atoi(arg2);
        low = URANGE( 0, low, weapon->top_weapon_msg - 1 );
        if( arg3 && is_number(arg3) )
        {
           high = atoi(arg3);
           high = URANGE( 0, high, weapon->top_weapon_msg -  1 );
           if( low > high )
           {
              x    = low;
              low  = high;
              high = x;
           }
        }
        else
           high = low;
     }
     else
     {
        low = 0;
        high = weapon->top_weapon_msg - 1;
     }
     ch_printf(ch, "&w&zWeapon Name&w: &B%s\n\r", weapon->name );
     ch_printf(ch, "&w&zSN&w: &B%2d &w&zWeapon Type&w: &B%s &w&zRequires Ammo&w: &B%s\n\r", weapon->sn, 
        weapon_type[weapon->type], weapon->requires_ammo == 0 ? "False"
                                                              : "True" );
     for( x = low; x <= high; x++ )
     {
        damtype = weapon->damtype[x];
        sprintf( buf, "&w&zDamtype&w:&B ");
        if( IS_SET( damtype, DAM_FIRE ) )
           strcat( buf, "Fire ");
        if( IS_SET( damtype, DAM_COLD ) )
           strcat( buf, "Cold " );
        if( IS_SET( damtype, DAM_ELECTRICITY ) )
           strcat( buf, "Electricity ");
        if( IS_SET( damtype, DAM_ENERGY ) )
           strcat( buf, "Energy ");
        if( IS_SET( damtype, DAM_BLUNT ) )
           strcat( buf, "Blunt ");
        if( IS_SET( damtype, DAM_PIERCE ) )
           strcat( buf, "Pierce ");
        if( IS_SET( damtype, DAM_SLASH ) )
           strcat( buf, "Slash " );
        if( IS_SET( damtype, DAM_ACID ) )
           strcat( buf, "Acid " );
        if( IS_SET( damtype, DAM_POISON ) )
           strcat( buf, "Poison " );
        if( IS_SET( damtype, DAM_DRAIN ) )
           strcat( buf, "Drain ");
        ch_printf(ch, "\n\r&w&zAttack&w: &B%2d &w&zAttack Message&w: &B%s %s \n\r", x, weapon->attackmsg[x], buf );
        ch_printf(ch, "&w&zStyle&w: &B%2d &w&zSkill Requirement&w: &B%3d\n\r", weapon->style[x], weapon->skill_req[x] );
        ch_printf(ch, "&w&zPriority Requirement&w: &B%2d &w&zPriority Shift&w: &B%2d\n\r", weapon->priority_req[x], weapon->priority_shift[x] );
        ch_printf(ch, "&w&zBalance Requirement&w:  &B%2d &w&zBalance Shift&w:  &B%2d\n\r&w", weapon->balance_req[x], weapon->balance_shift[x] );
     }
   }
}

/* Make a weapon into the weapons table. Well, since I'm using a super changing algorithm
 * I figured this was very appropriate. Makes weapon types to load into the weapons table.
 * -Arcturus
 */
void do_makeweapon( CHAR_DATA *ch, char *argument )
{
   WEAPON_DATA *weapon;

   if( argument[0] == '\0' )
   {
      send_to_char("&w&zSyntax&w: makeweapon <name>\n\r", ch);
      return;
   }
   if(top_weapon >= MAX_WEAPON_COUNT)
   {
      send_to_char("To make more weapon types, update hardcoded maximum.", ch);
      return;
   }
   if((weapon = get_weapon(argument)) != NULL )
   {
      send_to_char("Weapon already exists.\n\r", ch);
      return;
   }
   CREATE(weapon, WEAPON_DATA, 1);
   /* Initialize the weapon */
   weapon->name              = STRALLOC(argument);
   weapon->attackmsg[0]      = STRALLOC("hit");
   weapon->damtype[0]        = DAM_BLUNT;
   weapon->style[0]          = 0;
   weapon->skill_req[0]      = 0;
   weapon->priority_req[0]   = MIN_PRIORITY;
   weapon->priority_shift[0] = 0;
   weapon->balance_req[0]    = MIN_BALANCE;
   weapon->balance_shift[0]  = 0;
   weapon->top_weapon_msg    = 1;
   weapon->requires_ammo     = 0;
   weapon->type              = 0;
   weapon->flags             = 0;
   weapon->lowdice           = NULL;
   weapon->highdice          = NULL;
   weapon->hit_room          = NULL;
   weapon->hit_char          = NULL;
   weapon->miss_room         = NULL;
   weapon->miss_char         = NULL;
   weapon->top_component     = 0;
   weapon->weight_class      = 0;
   weapon->precision_class   = 0;
   weapon->vnum              = 0;
   weapon->timer             = 0;
   weapon->sn                = top_weapon;
   /* Done initialization. */
   weapons_table[top_weapon] = weapon;
   top_weapon++;
   save_weapons( );
   send_to_char("Done.\n\r", ch);
   return;
}


/* Adjust weapons attributes.
 * This is a pretty complex system, which accounts for engineering values
 * as well.
 * -Lajos
 */
void do_setweapon(CHAR_DATA *ch, char *argument)
{
   char arg1[MAX_INPUT_LENGTH];
   char arg2[MAX_INPUT_LENGTH];
   char arg3[MAX_INPUT_LENGTH];
   char arg4[MAX_INPUT_LENGTH];
   int sn;
   int value;
   int subfield;

   WEAPON_DATA *weapon;

   if(!str_cmp(argument, "save") )
   {
      send_to_char("Done.\n\r", ch);
      save_weapons();
      return;
   }
   argument = one_argument(argument, arg1);
   argument = one_argument(argument, arg2);

   if(argument[0] == '\0')
   {
      send_to_char("&w&zSyntax&w: setweapon <type> <field> <subfield> <value>\n\r", ch);
      send_to_char("&w&zSyntax&w: setweapon <type> create newattack\n\r", ch );
      send_to_char("&w&zSyntax&w: setweapon <type> create newcomponent\n\r", ch );
      send_to_char("&w&zSyntax&w: setweapon save\n\r", ch);
      send_to_char("&w&zFields for weapons are:\n\r", ch);
      send_to_char("&w name     flags    ammo    precision_class\n\r", ch );
      send_to_char("&w lowdice  highdice type    weight_class\n\r", ch );
      send_to_char("&w vnum     timer    hitchar hitroom\n\r", ch );
      send_to_char("&w missroom misschar \n\r", ch );
      send_to_char("&w&zFields for attacks are:\n\r", ch );
      send_to_char("&w attackmsg damtype style breq bshift\n\r", ch );
      send_to_char("&w preq      pshift  skreq rmattack\n\r", ch );
      send_to_char("&w&zFields for components are:\n\r", ch );
      send_to_char("&w csn    rmcaffect    caffect ctype\n\r", ch );
      send_to_char("&w cvalue rmcomponent  cflags\n\r", ch );
      return;
   }
   if((sn = get_weapon_sn(arg1)) == -1)
   {
      sn = atoi(arg1);
      if(sn < 0 || sn >= top_weapon)
      {
         send_to_char("Invalid weapon.\n\r", ch);
         return;
      }
   }
   if(!str_cmp(arg2, "create") )
   {
      if( !str_cmp(argument, "newattack" ) )
      {
         if( weapons_table[sn]->top_weapon_msg < MAX_WEAPON_MSG )
         {
            weapons_table[sn]->attackmsg[weapons_table[sn]->top_weapon_msg]      = STRALLOC("hit");
            weapons_table[sn]->damtype[weapons_table[sn]->top_weapon_msg]        = DAM_BLUNT;
            weapons_table[sn]->style[weapons_table[sn]->top_weapon_msg]          = 0;      
            weapons_table[sn]->priority_req[weapons_table[sn]->top_weapon_msg]   = MIN_PRIORITY;
            weapons_table[sn]->priority_shift[weapons_table[sn]->top_weapon_msg] = 0;
            weapons_table[sn]->balance_req[weapons_table[sn]->top_weapon_msg]    = MIN_BALANCE;
            weapons_table[sn]->balance_shift[weapons_table[sn]->top_weapon_msg]  = 0;
            weapons_table[sn]->skill_req[weapons_table[sn]->top_weapon_msg]      = 0;
            weapons_table[sn]->top_weapon_msg++;
            send_to_char("Ok.\n\r", ch );
            return;
         }
         send_to_char("That weapon already has the maximum attacks. Update max in mud.h\n\r", ch );
         return;
      }
      if( !str_cmp( argument, "newcomponent" ) )
      {
         if( weapons_table[sn]->top_component < MAX_WEAPON_COMPONENT )
         {
           COMPONENT_DATA *component;
           CREATE( component, COMPONENT_DATA, 1 );
           component->sn    = -1;
           component->asn   = -1;
           component->flags = 0;
           component->value = 0;
           component->type  = COMPONENT_OBJ_TYPE;
           component->atype = COMPONENT_OBJ_TYPE;
           component->first_affect = NULL;
           component->last_affect  = NULL;
           weapons_table[sn]->components[weapons_table[sn]->top_component] = component;
           weapons_table[sn]->top_component++;
           send_to_char( "Ok.\n\r", ch);
           return;
         }
         send_to_char("That weapon already has the maximum amount of components. Update max in mud.h\n\r", ch );
         return;
      }
      send_to_char("&w&zSyntax&w: setweapon <type> create newattack\n\r", ch );
      send_to_char("&w&zSyntax&w: setweapon <type> create newcomponent\n\r", ch );
   }
   if( !str_cmp(arg2, "rmattack" ) )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) )
      {
         send_to_char("&w&zSyntax&w: setweapon <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= weapons_table[sn]->top_weapon_msg )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      remove_attack( weapons_table[sn], subfield );
      
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp(arg2, "rmcomponent" ) )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) )
      {
         send_to_char("&w&zSyntax&w: setweapon <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= weapons_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      remove_component( weapons_table[sn], subfield );
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "name"))
   {
      if((weapon = get_weapon(argument)) != NULL)
      {
         send_to_char("Weapon name already in use.\n\r", ch);
         return;
      }
      STRFREE(weapons_table[sn]->name);
      weapons_table[sn]->name = STRALLOC( argument );
      send_to_char("Done.\n\r", ch);
      return;
   }

   if(!str_cmp(arg2, "ammo"))
   {
      if( is_number( argument ) )
      {
         subfield = atoi(argument);
         if( subfield != 0 && subfield != 1 )
         {
            send_to_char("Valid values are 0 and 1.\n\r", ch );
            return;
         }
         weapons_table[sn]->requires_ammo = subfield;
         send_to_char("Done.\n\r", ch);
         return;
      }
      else
      {
         if( !str_cmp( argument, "true" ) || !str_cmp(argument, "yes" ) )
            weapons_table[sn]->requires_ammo = TRUE;
         else if (!str_cmp(argument, "false" ) || !str_cmp(argument, "no" ) )
            weapons_table[sn]->requires_ammo = FALSE;
         else
         {
            send_to_char( "Valid keywords are true and false.\n\r", ch );
            return;
         }
         send_to_char("Done.\n\r", ch);
         return;
      }
      return;
   }

   if(!str_cmp(arg2, "damtype") )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) )
      {
         send_to_char("&w&zSyntax&w: setweapon <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= weapons_table[sn]->top_weapon_msg )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      while ( argument[0] != '\0' )
      {
         argument = one_argument( argument, arg3 );
         value = get_damtype( arg3 );
         if ( value < 0 )
              ch_printf( ch, "&w&zUnknown damtype&w: %s\n\r", arg3 );
         else
              TOGGLE_BIT( weapons_table[sn]->damtype[subfield], value );
      }
      send_to_char("Done.\n\r", ch);
      return;
   }

   if(!str_cmp(arg2, "attackmsg") )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) )
      {
         send_to_char("&w&zSyntax&w: setweapon <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= weapons_table[sn]->top_weapon_msg )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      STRFREE(weapons_table[sn]->attackmsg[subfield]);
      weapons_table[sn]->attackmsg[subfield] = STRALLOC(argument);
      send_to_char("Done.\n\r", ch);
      return;
   }
   if(!str_cmp(arg2, "style") )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number(argument) )
      {
         send_to_char("&w&zSyntax&w: setweapon <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= weapons_table[sn]->top_weapon_msg )
      {
         send_to_char("Attack out of range.\n\r", ch );
         return;
      }
      weapons_table[sn]->style[subfield] = atoi(argument);
      send_to_char("Done.\n\r", ch);
      return;
   }

   if(!str_cmp(arg2, "preq") )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number(argument) )
      {
         send_to_char("&w&zSyntax&w: setweapon <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= weapons_table[sn]->top_weapon_msg )
      {
         send_to_char("Attack out of range.\n\r", ch );
         return;
      }
      weapons_table[sn]->priority_req[subfield] = atoi(argument);
      send_to_char("Done.\n\r", ch);
      return;
   }

   if(!str_cmp(arg2, "breq") )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number(argument) )
      {
         send_to_char("&w&zSyntax&w: setweapon <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= weapons_table[sn]->top_weapon_msg )
      {
         send_to_char("Attack out of range.\n\r", ch );
         return;
      }
      weapons_table[sn]->balance_req[subfield] = atoi(argument);
      send_to_char("Done.\n\r", ch);
      return;
   }

   if(!str_cmp(arg2, "pshift") )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number(argument) )
      {
         send_to_char("&w&zSyntax&w: setweapon <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= weapons_table[sn]->top_weapon_msg )
      {
         send_to_char("Attack out of range.\n\r", ch );
         return;
      }
      weapons_table[sn]->priority_shift[subfield] = atoi(argument);
      send_to_char("Done.\n\r", ch);
      return;
   }
   if(!str_cmp(arg2, "bshift") )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number(argument) )
      {
         send_to_char("&w&zSyntax&w: setweapon <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= weapons_table[sn]->top_weapon_msg )
      {
         send_to_char("Attack out of range.\n\r", ch );
         return;
      }
      weapons_table[sn]->balance_shift[subfield] = atoi(argument);
      send_to_char("Done.\n\r", ch);
      return;
   }

   if(!str_cmp(arg2, "skreq") )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number(argument) )
      {
         send_to_char("&w&zSyntax&w: setweapon <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= weapons_table[sn]->top_weapon_msg )
      {
         send_to_char("Attack out of range.\n\r", ch );
         return;
      }
      weapons_table[sn]->skill_req[subfield] = atoi(argument);
      send_to_char("Done.\n\r", ch);
      return;
   }

   if(!str_cmp(arg2, "type") )
   {
      if((value = get_weapontype(argument)) < 0)
         value = atoi( argument );

      if(value < 0 || value > FWEAPON_MAX)
      {
         ch_printf( ch, "&w&zUnknown weapon type&w: %s.\n\r", argument );
         do_weaponfamilies(ch, "");
         return;
      }
      weapons_table[sn]->type = value;
      send_to_char("Done.\n\r", ch);
      return;
   }
   /* Mainly stuff for engineering now. */
   if(!str_cmp(arg2, "vnum" ) )
   {
      value = atoi(argument);
      if( value <= 0 )
      {
         send_to_char("Use non-negative values please.\n\r", ch );
         return;
      }
      weapons_table[sn]->vnum = value;
      send_to_char("Done.\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "timer") )
   {
      value = atoi(argument);
      if( value < 0 || value > 60 )
      {
         send_to_char("Values between 0 and 60 are acceptable.\n\r", ch );
         return;
      }
      weapons_table[sn]->timer = value;
      send_to_char("Done.\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "max_ammo" ) )
   {
      value = atoi(argument );
      if( value < 0 )
      {
         send_to_char("Value must be positive.\n\r", ch );
         return;
      }
      weapons_table[sn]->max_ammo = value;
      send_to_char("Done.\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "hitchar" ) )
   {
      if( weapons_table[sn]->hit_char )
         STRFREE( weapons_table[sn]->hit_char );
      smash_tilde(argument);
      weapons_table[sn]->hit_char = STRALLOC( argument );
      send_to_char("Done\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "misschar" ) )
   {
      if( weapons_table[sn]->miss_char )
         STRFREE( weapons_table[sn]->miss_char );
      smash_tilde(argument);
      weapons_table[sn]->miss_char = STRALLOC( argument );
      send_to_char("Done.\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "hitroom" ) )
   {
      if( weapons_table[sn]->hit_room )
         STRFREE( weapons_table[sn]->hit_room );
      smash_tilde(argument);
      weapons_table[sn]->hit_room = STRALLOC( argument );
      send_to_char("Done\n\r.", ch );
      return;
   }
   if(!str_cmp(arg2, "missroom" ) )
   {
      if( weapons_table[sn]->miss_room )
         STRFREE( weapons_table[sn]->miss_room );
      smash_tilde(argument);
      weapons_table[sn]->miss_room = STRALLOC( argument );
      send_to_char("Done.\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "precision_class" ) )
   {
      /* May update after precision classes are further defined */
      value = atoi( argument );

      if(value < 0 )
      {
         ch_printf( ch, "Precision class out of range.\n\r" );
         return;
      }
      weapons_table[sn]->precision_class = value;
      send_to_char("Done.\n\r", ch);
      return;
   }
   if( !str_cmp( arg2, "weight_class" ) )
   {
      /* May update after weight classes are further defined */
      value = atoi( argument );

      if(value < 0 )
      {
         ch_printf( ch, "Weight class out of range.\n\r" );
         return;
      }
      weapons_table[sn]->weight_class = value;
      send_to_char("Done.\n\r", ch);
      return;
   }
   if( !str_cmp( arg2, "lowdice" ) )
   {
      STRFREE(weapons_table[sn]->lowdice);
      smash_tilde(argument);
      weapons_table[sn]->lowdice = STRALLOC(argument);
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp( arg2, "highdice" ) )
   {
      STRFREE(weapons_table[sn]->highdice);
      smash_tilde(argument);
      weapons_table[sn]->highdice = STRALLOC(argument);
      send_to_char( "Done.\n\r", ch );
      return;   
   } 
   if( !str_cmp( arg2, "flags" ) )
   {
      if( argument[0] == '\0' )
      {
         do_weapon_flags( ch, "" );
         return;
      }
      while ( argument[0] != '\0' )
      {
         argument = one_argument( argument, arg3 );
         value = get_weapon_flag( arg3 );
         if ( value < 0 )
              ch_printf( ch, "&w&zUnknown weapon flag&w: %s\n\r", arg3 );
         else
              TOGGLE_BIT( weapons_table[sn]->flags, (1 << value) );
      }
      send_to_char( "Done.\n\r", ch );
      return;
   }      
   /* Now onto the component section */
   if(!str_cmp(arg2, "cflags") )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) )
      {
         send_to_char("&w&zSyntax&w: setweapon <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= weapons_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      if( argument[0] == '\0' )
      {
         do_component_flags( ch, "" );
         return;
      }
      while ( argument[0] != '\0' )
      {
         argument = one_argument( argument, arg3 );
         value = get_component_flag( arg3 );
         if ( value < 0 )
              ch_printf( ch, "&w&zUnknown component flag&w: %s\n\r", arg3 );
         else
              TOGGLE_BIT( weapons_table[sn]->components[subfield]->flags, (1 << value ) );
      }
      send_to_char("Done.\n\r", ch);
      return;
   }
   if( !str_cmp(arg2, "csn" ) || !str_cmp(arg2, "csn2")  )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) )
      {
         send_to_char("&w&zSyntax&w: setweapon <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= weapons_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      if( weapons_table[sn]->components[subfield]->type == COMPONENT_OBJ_TYPE )
      {
         value = get_otype( argument );
         if( value == -1 )      
            value = atoi(argument);
      }
      else
         value = atoi(argument);
      if( value < 0 )
      {
         send_to_char( "CSN must not be negative.\n\r", ch );
         return;
      }
      if( !str_cmp(arg2, "csn" ) )
         weapons_table[sn]->components[subfield]->sn = value;
      else
         weapons_table[sn]->components[subfield]->asn = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp(arg2, "ctype" ) || !str_cmp(arg2, "ctype2") )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number( argument ) )
      {
         send_to_char("&w&zSyntax&w: setweapon <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= weapons_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      value = atoi(argument);
      if( value != 0 && value != 1 )
      {
         send_to_char( "Type must be 0 or 1.\n\r", ch );
         return;
      }
      if(!str_cmp(arg2, "ctype") )
         weapons_table[sn]->components[subfield]->type = value;
      else
         weapons_table[sn]->components[subfield]->atype = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp(arg2, "cvalue" ) )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number( argument ) )
      {
         send_to_char("&w&zSyntax&w: setweapon <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= weapons_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      value = atoi(argument);
      if( value < 0 || value > 5 )
      {
         send_to_char( "Object value must be between 0 and 5.\n\r", ch );
         return;
      }
      weapons_table[sn]->components[subfield]->value = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp(arg2, "caffect" ) )
   {
      CAFFECT *paf;
      sh_int loc;
      int bitv;
      char buf[MAX_STRING_LENGTH];

      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) )
      {
         send_to_char("&w&zSyntax&w: setweapon <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= weapons_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }

        argument = one_argument( argument, arg4 );
        if ( !arg4 || arg4[0] == '\0' || !argument || argument[0] == 0 )
        {
           send_to_char( "&WUsage&w: setweapon <type> caffect <location> <value>\n\r", ch );
           do_affecttypes(ch, "");
           return;
        }
        loc = get_atype( arg4 );
        if ( loc < 1 )
        {
             ch_printf( ch, "&w&zUnknown field&w: %s\n\r", arg4 );
             return;
        }
        if ( loc >= APPLY_AFFECT && loc < APPLY_WEAPONSPELL )
        {
           bitv = 0;
           while ( argument[0] != '\0' )
           {
                argument = one_argument( argument, arg3 );
                if ( loc == APPLY_AFFECT )
                  value = get_aflag( arg3 );
                else
                  value = get_risflag( arg3 );
                if ( value < 0 || value > 31 )
                  ch_printf( ch, "&w&zUnknown flag&w: %s\n\r", arg3 );
                else
                  SET_BIT( bitv, 1 << value );
           }
           if ( !bitv )
             return;
           value = bitv;
           sprintf( buf, "%d", value );           
        }
        else
           sprintf( buf, "%s", argument );
        CREATE( paf, CAFFECT, 1 );
        paf->type               = -1;
        paf->location           = loc;
        paf->modifier           = STRALLOC( buf );
        paf->next               = NULL;
        LINK( paf, weapons_table[sn]->components[subfield]->first_affect, 
                   weapons_table[sn]->components[subfield]->last_affect, next, prev );
        send_to_char( "Done.\n\r", ch );
        return;
   }
   if( !str_cmp( arg2, "rmcaffect" ) )
   {
      CAFFECT *paf;
      bool fMatch = FALSE;
      int x; 

      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number( argument ) )
      {
         send_to_char("&w&zSyntax&w: setweapon <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= weapons_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      value = atoi(argument);
      x = 0;
      for( paf = weapons_table[sn]->components[subfield]->first_affect; paf; paf = paf->next )
      {
         if( x == value )
         {
            UNLINK( paf, weapons_table[sn]->components[subfield]->first_affect, 
                         weapons_table[sn]->components[subfield]->last_affect, next, prev );
            DISPOSE( paf );
            fMatch = TRUE;
            break;
         }
         x++;
      }
      if( !fMatch )
      {
         send_to_char("Affect not found in list.\n\r", ch );
         return;
      }
      send_to_char( "Done.\n\r", ch );
      return;
   }
   do_setweapon(ch, "");
   return;
}

bool uses_ammo( OBJ_DATA *wield )
{
   if( wield->value[3] < 0 || wield->value[3] >= top_weapon )
      return FALSE;
   if( weapons_table[wield->value[3]]->requires_ammo )
      return TRUE;
   if( IS_SET( weapons_table[wield->value[3]]->flags, WEAPON_REQUIRES_AMMO ) )
      return TRUE;
   return FALSE;
}

bool can_reload(OBJ_DATA *weapon, OBJ_DATA *ammo)
{
   OBJ_DATA *temp_weapon, *temp_ammo;
   if( weapon->item_type != ITEM_WEAPON )
   {
      if( ammo->item_type != ITEM_WEAPON )
         return FALSE;
      else
      {
         temp_weapon = ammo;
         temp_ammo   = weapon;
      }
   }
   else
   {
      temp_weapon = weapon;
      temp_ammo   = ammo;
   }
   if( temp_weapon->value[3] < 0 || temp_weapon->value[3] >= top_weapon )
       return FALSE;
   if( !uses_ammo( temp_weapon ) )
       return FALSE;
   switch(temp_ammo->item_type)
   {
   default: return FALSE;
   case ITEM_BATTERY:
   case ITEM_AMMO:
   case ITEM_FUELCELL:
   case ITEM_SLUGAMMO:
   case ITEM_BOLT:
   case ITEM_FLECHETTE:
        break;
   }

   switch( weapons_table[temp_weapon->value[3]]->type )
   {
   default: return FALSE;
   case FWEAPON_AXE:
   case FWEAPON_BLADE:
   case FWEAPON_LIGHTSABER:
   case FWEAPON_WHIP:
   case FWEAPON_BLUDGEON:
   case FWEAPON_SWORD:
   case FWEAPON_SPEAR:
      if( temp_ammo->item_type != ITEM_BATTERY )
         return FALSE;
      return TRUE;
   case FWEAPON_BLASTER:
      if( temp_ammo->item_type != ITEM_AMMO )
         return FALSE;
      if( temp_ammo->value[0] > temp_weapon->value[5] )
         return FALSE;
      return TRUE;
   case FWEAPON_SLUGTHROWER:
      if( temp_ammo->item_type != ITEM_SLUGAMMO )
         return FALSE;
      if( temp_ammo->value[1] != temp_weapon->value[2] || temp_ammo->value[0] > temp_weapon->value[5] )
         return FALSE;
      return TRUE;
   case FWEAPON_FLAMETHROWER: 
      if( temp_ammo->item_type != ITEM_FUELCELL )
         return FALSE;
      if( temp_ammo->value[0] > temp_weapon->value[5] )
         return FALSE;
      return TRUE;
   case FWEAPON_BOWCASTER:
      if( temp_ammo->item_type != ITEM_BOLT )
         return FALSE;
      if( temp_ammo->value[0] > temp_weapon->value[5] )
         return FALSE;
      return TRUE;
   case FWEAPON_FLECHETTE:
      if( temp_ammo->item_type != ITEM_FLECHETTE )
         return FALSE;
      if( temp_ammo->value[0] > temp_weapon->value[5] )
         return FALSE;
      return TRUE;
   }
   return FALSE;
}

/* Arcturus' version of the reload code, as opposed to do_ammo.
 * Will probably update both, but its easier to update the do_reload code,
 * without too much problems or confusion.
 */
void do_reload( CHAR_DATA *ch, char *argument )
{
   char arg[MAX_INPUT_LENGTH], arg2[MAX_INPUT_LENGTH];
   OBJ_DATA *weapon, *ammo;

   argument = one_argument(argument, arg);
   strcpy(arg2, argument);

   if(arg2[0] == '\0')
   {
      send_to_char("&RSyntax: reload <weapon> <ammo>\n\r", ch);
      return;
   }
  
   if ( ( weapon = get_obj_carry( ch, arg ) ) == NULL )
   {
       if( ( weapon = get_obj_wear( ch, arg ) ) == NULL )
       {
          send_to_char("&RYou do not have that item.&w\n\r", ch );
          return;
       }
   }
   switch(weapon->item_type)
   {
   default:
      send_to_char("That is not a weapon or ammo type.\n\r", ch);
      return;
   case ITEM_WEAPON:
   case ITEM_BATTERY:
   case ITEM_AMMO:
   case ITEM_FUELCELL:
   case ITEM_SLUGAMMO:
   case ITEM_BOLT:
   case ITEM_FLECHETTE:
      break;
   }
   if ( ( ammo = get_obj_carry( ch, arg2 ) ) == NULL )
   {
       if( ( ammo = get_obj_wear( ch, arg2 ) ) == NULL )
       {
          send_to_char("&RYou do not have that item.&w\n\r", ch );
          return;
       }
   }
   switch(ammo->item_type)
   {
   default:
      send_to_char("That is not a weapon or ammo type.\n\r", ch);
      return;
   case ITEM_WEAPON:
      if( can_reload(ammo, weapon) )
      {
         if(weapon->item_type == ITEM_WEAPON)
         {
            send_to_char("Thats not acceptable ammunition.\n\r", ch);
            return;
         }
         separate_obj( weapon );
         if( ammo->value[4] > 0 )
            unload_message( ch, ammo ); /* Unload the current clip. */
         load_weapon( ch, ammo, weapon );
         return;
      }
      send_to_char("Thats not acceptable ammunition.\n\r", ch);
      return;
   case ITEM_BATTERY:
   case ITEM_AMMO:
   case ITEM_FUELCELL:
   case ITEM_SLUGAMMO:
   case ITEM_BOLT:
   case ITEM_FLECHETTE:
      if( can_reload(weapon, ammo) )
      {
         if(weapon->item_type != ITEM_WEAPON )
         {
             send_to_char("Thats not acceptable ammunition.\n\r", ch);
             return;
         }
         separate_obj( ammo );
         if( weapon->value[4] > 0 )
            unload_message( ch, weapon );
         load_weapon( ch, weapon, ammo );
         return;
      }
      break;
   }
   send_to_char("Thats not acceptable ammunition.\n\r", ch);
   return;
}

/* Much easier to separate all parts of the function to reload. 
 * At least I think so, also makes it easier to modify weapon types,
 * in case I ever wish to add more. 
 * -Arcturus
 */
void reload_message(CHAR_DATA *ch, OBJ_DATA *weapon)
{
   if( weapon->value[3] < 0 || weapon->value[3] >= top_weapon )
      return;
   switch( weapons_table[weapon->value[3]]->type )
   {
   default:
   case FWEAPON_FLECHETTE:
      ch_printf(ch, "You load the weapon.\n\r");
      act( AT_PLAIN, "$n loads $p.", ch, weapon, NULL, TO_ROOM );
      return;
   case FWEAPON_LIGHTSABER:
      ch_printf( ch, "You replace your power cell.\n\r" );
      act( AT_PLAIN, "$n replaces the power cell in $p.", ch, weapon, NULL, TO_ROOM );
      act( AT_PLAIN, "$p ignites with a bright glow.", ch, weapon, NULL, TO_ROOM );
      sound_to_room( ch->in_room, "!!SOUND(saber.wav V=100 P=100)" );
      return;
   case FWEAPON_SLUGTHROWER:
      ch_printf( ch, "You slap a new clip in place.\n\r" );
      act( AT_PLAIN, "$n slaps a new clip into $p.", ch, weapon, NULL, TO_ROOM );
      return;
   case FWEAPON_BLASTER:
      ch_printf( ch, "You insert a new ammunition cell.\n\r");
      act( AT_PLAIN, "$n inserts the new ammunition cell in $p.", ch, weapon, NULL, TO_ROOM );
      return;
   case FWEAPON_FLAMETHROWER:
      ch_printf( ch, "You install a new fuel cartridge.\n\r");
      act( AT_PLAIN, "$n installs a new fuel cartridge in $p.", ch, weapon, NULL, TO_ROOM );
      return;
   case FWEAPON_BOWCASTER:
      ch_printf( ch, "You insert a new quarrel pack.\n\r");
      act( AT_PLAIN, "$n inserts a new quarrel pack in $p.", ch, weapon, NULL, TO_ROOM );
      return;
   }
}

/* Much easier to handle this stuff all in one place.
 * since I've got an unload command, might as well put it
 * all together and group it by parts. Makes it easier to change
 * if I need to.
 * -Arcturus
 */
void unload_message(CHAR_DATA *ch, OBJ_DATA *weapon)
{
   if( weapon->value[3] < 0 || weapon->value[3] >= top_weapon )
       return;
   switch( weapons_table[weapon->value[3]]->type )
   {
   default:
   case FWEAPON_FLECHETTE:
      ch_printf(ch, "You unload the weapon.\n\r");
      act( AT_PLAIN, "$n unloads $p.", ch, weapon, NULL, TO_ROOM );
      return;
   case FWEAPON_LIGHTSABER:
      ch_printf( ch, "You remove the power cell.\n\r");
      act( AT_PLAIN, "$n removes the power cell from $p.", ch, weapon, NULL, TO_ROOM );
      return;
   case FWEAPON_SLUGTHROWER:
      ch_printf( ch, "You eject the clip.\n\r" );
      act( AT_PLAIN, "$n ejects the clip from $p.", ch, weapon, NULL, TO_ROOM );
      return;
   case FWEAPON_BLASTER:
      ch_printf( ch, "You unload the ammunition cell.\n\r");
      act( AT_PLAIN, "$n unloads the ammunition cell from $p.", ch, weapon, NULL, TO_ROOM );
      return;
   case FWEAPON_BOWCASTER:
      ch_printf( ch, "You eject the quarrel pack.");
      act( AT_PLAIN, "$n ejects the quarrels from $p.", ch, weapon, NULL, TO_ROOM );
      return;
   }
}


void load_weapon(CHAR_DATA *ch, OBJ_DATA *weapon, OBJ_DATA *ammo)
{
    weapon->value[4] = ammo->value[0];
    oprog_use_trigger( ch, ammo, NULL, weapon, NULL );
    oprog_use_trigger( ch, weapon, NULL, ammo, NULL );
    reload_message(ch, weapon);
    separate_obj( ammo );
    extract_obj( ammo );
    return;
}

void do_show_weapon( CHAR_DATA *ch, char *argument )
{
   int sn;
   int x;
   bool list = TRUE;
   WEAPON_DATA * weapon;
   char arg1[MAX_INPUT_LENGTH];
   char arg2[MAX_INPUT_LENGTH];
   char arg3[MAX_INPUT_LENGTH];
   int low, high;


   argument = one_argument( argument, arg1 );
   argument = one_argument( argument, arg2 );
   argument = one_argument( argument, arg3 );

   if( arg1 && arg1[0] != '\0' )
   {
      if( is_number( arg1 ) )
      {
         if( (weapon = get_weapon_by_sn( atoi(arg1) )) != NULL )
             list = FALSE;
      }
      else if( (weapon = get_weapon( arg1 )) != NULL)
         list = FALSE;
   }
   if( list )
   {
      for( sn = 0; sn < top_weapon; sn++)
      {
        ch_printf(ch, "&w&zSN&w: &B%2d &w&zComponents&w:&B %3d &w&zWeapon Name&w: &B%s\n\r", weapons_table[sn]->sn,
           weapons_table[sn]->top_component, weapons_table[sn]->name );
      }
      return;
   }
   else
   {
     if( arg2 && is_number(arg2) )
     {
        low = atoi(arg2);
        low = URANGE( 0, low, weapon->top_component - 1 );
        if( arg3 && is_number(arg3) )
        {
           high = atoi(arg3);
           high = URANGE( 0, high, weapon->top_component -  1 );
           if( low > high )
           {
              x    = low;
              low  = high;
              high = x;
           }
        }
        else
           high = low;
     }
     else
     {
        low = 0;
        high = weapon->top_component - 1;
     }
     ch_printf(ch, "&w&zWeapon Name&w: &B%s\n\r", weapon->name );
     ch_printf(ch, "&w&zSN&w: &B%2d &w&zWeapon Type&w: &B%s &w&zRequires Ammo&w: &B%s\n\r", weapon->sn,
        weapon_type[weapon->type], weapon->requires_ammo == 0 ? "False"
                                                              : "True" );
     ch_printf(ch, "&w&zFlags&w: &B%s\n\r", flag_string( weapon->flags, weapon_flags ) );
     ch_printf(ch, "&w&zVnum&w: &B%7d &w&zTimer&w:&B %2d &w&zMax_Ammo&w:&B %5d\n\r", weapon->vnum, weapon->timer, weapon->max_ammo );
     ch_printf(ch, "&w&zLowDice&w: &B%10s &w&zHighDice&w: &B%10s\n\r", weapon->lowdice  == NULL ? " " : weapon->lowdice, 
                                                                       weapon->highdice == NULL ? " " : weapon->highdice );
     ch_printf(ch, "&w&zPrecision Class&w: &B%d &w&zWeight Class&w: &B%d\n\r", weapon->precision_class, weapon->weight_class );
     if( weapon->hit_char )
         ch_printf( ch, "&w&zHitchar&w:  %s\n\r", weapon->hit_char );
     if( weapon->hit_room )
         ch_printf( ch, "&w&zHitroom&w:  %s\n\r", weapon->hit_room );
     if( weapon->miss_char )
         ch_printf( ch, "&w&zMisschar&w: %s\n\r", weapon->miss_char );
     if( weapon->miss_room )
         ch_printf( ch, "&w&zMissroom&w: %s\n\r", weapon->miss_room );
     /* Components section */
     if( weapon->top_component )
     {
        ch_printf( ch, "\n\r&w&zComponent List:\n\r" );
        for( x = low; x <= high; x++ )
        {
         
           if( weapon->components[x]->type == COMPONENT_OBJ_TYPE )
           {
              if( weapon->components[x]->sn <= MAX_ITEM_TYPE && weapon->components[x]->sn >= 0)
                  ch_printf( ch, "&w&zCN&w: &B%3d &w&zSN&w:  &B%3d &w&zObject Type: &B%s\n\r", x, weapon->components[x]->sn, o_types[weapon->components[x]->sn] );
              else
                  ch_printf( ch, "&w&zCN&w: &B%3d &w&zSN&w:  &B%3d &w&zObject Type: &BInvalid\n\r", x, weapon->components[x]->sn );
           }
           else
           {         
              OBJ_INDEX_DATA *obj;
              obj = get_obj_index( weapon->components[x]->sn );
              if( obj )
                 ch_printf( ch, "&w&zCN&w: &B%3d &w&zSN&w:  &B%3d &w&zObject: &w%s\n\r", x, weapon->components[x]->sn, obj->short_descr );
              else
                 ch_printf( ch, "&w&zCN&w: &B%3d &w&zSN&w:  &B%3d &w&zObject: &BInvalid\n\r", x, weapon->components[x]->sn );
           }
           if( weapon->components[x]->atype == COMPONENT_OBJ_TYPE )
           {
              if( weapon->components[x]->asn <= MAX_ITEM_TYPE && weapon->components[x]->asn >= 0)
                  ch_printf( ch, "&w&zCN&w: &B%3d &w&zASN&w: &B%3d &w&zObject Type: &B%s\n\r", x, weapon->components[x]->asn,o_types[weapon->components[x]->asn] );
              else
                  ch_printf( ch, "&w&zCN&w: &B%3d &w&zASN&w: &B%3d &w&zObject Type: &BInvalid\n\r", x, weapon->components[x]->asn );
           }
           else
           {
              OBJ_INDEX_DATA *obj;
              obj = get_obj_index( weapon->components[x]->asn );
              if( obj )
                 ch_printf( ch, "&w&zCN&w: &B%3d &w&zASN&w: &B%3d &w&zObject: &w%s\n\r", x, weapon->components[x]->asn, obj->short_descr );
              else
                 ch_printf( ch, "&w&zCN&w: &B%3d &w&zASN&w: &B%3d &w&zObject: &BInvalid\n\r", x, weapon->components[x]->asn );
           }

           ch_printf( ch, "&w&zFlags&w: &B%s\n\r", flag_string( weapon->components[x]->flags, component_flags ) );
           if( IS_SET( weapon->components[x]->flags, COMPONENT_AFFECT_DAMAGE ) )
              ch_printf(ch, "&w&zRelies on components value&w: &B%d\n\r", weapon->components[x]->value );
           if( weapon->components[x]->first_affect )
           {
              CAFFECT *paf;
              paf = weapon->components[x]->first_affect;
              for( ; paf; paf = paf->next )
                 ch_printf( ch, "&w&zAffects &B%s &w&zby &B%s.&w\n\r", affect_loc_name( paf->location ), paf->modifier );
           }
           ch_printf(ch, "\n\r");
        }
     }
   }
}

void remove_component( WEAPON_DATA *weapon, int cn)
{
   int x;
   COMPONENT_DATA * swap;

   for( x = cn; x < (weapon->top_component - 1); x++ )
   {
      /* Swap it out to the end of the array. */
      if( x == cn )
      {
         swap                    = weapon->components[x];
         weapon->components[x]   = weapon->components[x+1];
         weapon->components[x+1] = swap; 
         cn++;
      }
   }
   unload_component( weapon->components[--weapon->top_component] );
}

void unload_component( COMPONENT_DATA *component )
{

    CAFFECT *af;
    while( component->first_affect != NULL )
    {
       af = component->first_affect;
       component->first_affect = af->next;
       DISPOSE(af);
    }
            
    DISPOSE( component );
}


void remove_attack( WEAPON_DATA *weapon, int an )
{
   char *swap;
   int x;
   int swapint;

   if( an > weapon->top_weapon_msg )
       return;

   for( x = an; x < (weapon->top_weapon_msg - 1); x++ )
   {
      /* Swap the values to the end */
      if( x == an )
      {
          swap                         = weapon->attackmsg[an];
          weapon->attackmsg[an]        = weapon->attackmsg[an+1];
          weapon->attackmsg[an+1]      = swap;
          swapint                      = weapon->damtype[an];
          weapon->damtype[an]          = weapon->damtype[an+1];
          weapon->damtype[an+1]        = swapint;
          swapint                      = weapon->style[an];
          weapon->style[an]            = weapon->style[an+1];
          weapon->style[an+1]          = swapint;
          swapint                      = weapon->skill_req[an];
          weapon->skill_req[an]        = weapon->skill_req[an+1];
          weapon->skill_req[an+1]      = swapint;
          swapint                      = weapon->priority_req[an];
          weapon->priority_req[an]     = weapon->priority_req[an+1];
          weapon->priority_req[an+1]   = swapint;
          swapint                      = weapon->priority_shift[an];
          weapon->priority_shift[an]   = weapon->priority_shift[an+1];
          weapon->priority_shift[an+1] = swapint;
          swapint                      = weapon->balance_req[an];
          weapon->balance_req[an]      = weapon->balance_req[an+1];
          weapon->balance_req[an+1]    = swapint;
          swapint                      = weapon->balance_shift[an];
          weapon->balance_shift[an]    = weapon->balance_shift[an+1];
          weapon->balance_shift[an+1]  = swapint;
          an++;
      }
   }
   an = weapon->top_weapon_msg - 1;
   STRFREE( weapon->attackmsg[an] );
   weapon->damtype[an]        = 0;
   weapon->style[an]          = 0;
   weapon->skill_req[an]      = 0;
   weapon->priority_req[an]   = MIN_PRIORITY;
   weapon->priority_shift[an] = 0;
   weapon->balance_req[an]    = MIN_BALANCE;
   weapon->balance_shift[an]  = 0;
   weapon->top_weapon_msg--;
   return;
}

void do_weapon_flags(CHAR_DATA *ch, char *argument )
{
  int loc;
  ch_printf(ch, "Weapon flags are as follows.\n\r");
  for(loc = 0; loc < MAX_WEAPON_FLAG; loc++)
  {
     ch_printf(ch, "%-15s ", weapon_flags[loc]);
     if( (loc+1) %4 == 0 )
       ch_printf(ch, "\n\r");
  }
  return;
}

void do_component_flags( CHAR_DATA *ch, char *argument )
{
   int loc;
   ch_printf(ch, "Component flags are as follows.\n\r");
   for(loc = 0; loc < MAX_COMPONENT_FLAG; loc++)
   {
      ch_printf(ch, "%-15s ", component_flags[loc]);
      if( (loc+1) %4 == 0 )
        ch_printf(ch, "\n\r");
   }
   return;
}

void do_weapon_info( CHAR_DATA *ch, char *argument )
{
   int sn;
   bool list = TRUE;
   WEAPON_DATA * weapon;
   char arg1[MAX_INPUT_LENGTH];
   OBJ_INDEX_DATA *obj;

   argument = one_argument( argument, arg1 );

   if( arg1 && arg1[0] != '\0' )
   {
      if( is_number( arg1 ) )
      {
         if( (weapon = get_weapon_by_sn( atoi(arg1) )) != NULL )
             list = FALSE;
      }
      else if( (weapon = get_weapon( arg1 )) != NULL)
         list = FALSE;
   }
   if( list )
   {
      ch_printf( ch, "&w&zC&w = &zCraftable &w:&z N&w = &zName\n\r" );
      for( sn = 0; sn < top_weapon; sn++)
      {
        if( sn % 2 == 0 )
           ch_printf( ch, "\n\r" );

        ch_printf(ch, "&w&z[ID&w: %2d &zC&w: %3s &zN&w: %-20s&z] ", weapons_table[sn]->sn, 
                  IS_SET( weapons_table[sn]->flags, WEAPON_CRAFTABLE ) ? "Yes" : "No", weapons_table[sn]->name );
      }
      ch_printf( ch, "\n\r" );
      return;
   }
   ch_printf(ch, "&w&zWeapon Name&w: %s\n\r", weapon->name );
   ch_printf(ch, "&w&zID&w: %2d &zWeapon Type&w: %s &zTwo Handed&w: %s \n\r", weapon->sn, weapon_type[weapon->type],
             IS_SET( weapon->flags, WEAPON_TWOHANDED ) ? "Yes" : "No" );

   if( IS_SET( weapon->flags, WEAPON_CRAFTABLE ) && weapon->top_component )
       show_weapon_components( weapon, ch );
}

void do_makeclip( CHAR_DATA *ch, char *argument )
{
   char arg[MAX_INPUT_LENGTH];
   char buf[MAX_STRING_LENGTH];
   OBJ_DATA *obj;
   OBJ_DATA *ammo;
   OBJ_INDEX_DATA *pObjIndex;
   int a_an;
   char first;
   int max_size;
   int min_size;

   int size, vnum; 
   argument = one_argument( argument, arg );

   if( !argument || argument[0] == '\0' || !is_number(argument) )
   {
      ch_printf( ch, "&RSyntax: makeclip <magazine> <size>\n\r" );
      return;
   }

   if( (obj = get_obj_carry( ch, arg)) == NULL )
   {
      ch_printf( ch, "You have to be carrying the magazine to make a clip from it.\n\r" );
      return;
   }
   size = atoi(argument);

   if( obj->item_type != ITEM_MAGAZINE  )
   {
      ch_printf( ch, "That isn't a magazine.\n\r" );
      return;
   }
   min_size = 0;
   switch( obj->value[0] )
   {
   default: 
      ch_printf( ch, "This magazine does not contain legitimate ammo.\n\r" ); 
      return;
   case ITEM_SLUGAMMO:  max_size = 500; break;
   case ITEM_BOLT:      max_size = 200; break;
   case ITEM_BATTERY:   min_size = 100; max_size = 1000; break;
   case ITEM_AMMO:      max_size = 2000; break;
   case ITEM_FUELCELL:  max_size = 200; break;
   case ITEM_FLECHETTE: max_size = 200; break;
   }
   if( size > max_size )
   {
      ch_printf( ch, "You can only draw %d rounds at a time.\n\r", max_size );
      return;
   }
   if( min_size && size < min_size )
   { 
      ch_printf( ch, "You need to draw at least %d rounds.\n\r", min_size );
      return; 
   }
   if( size > obj->value[2] )
   {
      ch_printf( ch, "This magazine only has %d rounds.\n\r", obj->value[2] );
      return;
   }
   vnum = 1115;
   pObjIndex = 	get_obj_index( vnum );
   if( pObjIndex == NULL )
   {
      ch_printf( ch, "Command currently does not work, contact administration.\n\r" );
      return;
   }
   first = LOWER(o_types[obj->value[0]][0]);
   if( first == 'a' || first == 'e' || first == 'i' || first == 'o' || first == 'u' )
       a_an = 2;
   else
       a_an = 1;

   separate_obj( obj );
   ammo = create_object( pObjIndex, ch->top_level );
   obj->value[2]  -= size;
   ammo->item_type = obj->value[0];
   ammo->value[0]  = size;
   ammo->value[1]  = obj->value[3];
   STRFREE( ammo->name );
   sprintf( buf, "%s %s clip", a_an == 1 ? "A" : "An", o_types[ammo->item_type] );
   ammo->name = STRALLOC( buf );
   STRFREE( ammo->short_descr );
   ammo->short_descr = STRALLOC( buf );
   sprintf( buf, "%s clip of %s is gathering dust.", a_an == 1 ? "A" : "An", o_types[ammo->item_type] );
   STRFREE( ammo->description );
   ammo->description = STRALLOC( buf );
   obj_to_char( ammo, ch );
   switch( ammo->item_type )
   {
   default:
   case ITEM_SLUGAMMO:
      sprintf( buf, "$n draws %d 0.%dmm rounds from $p.", ammo->value[0], obj->value[3] );
      act( AT_ACTION, buf, ch, obj, NULL, TO_ROOM );
      sprintf( buf, "You draw %d 0.%dmm rounds from $p.", ammo->value[0], obj->value[3] );
      act( AT_ACTION, buf, ch, obj, NULL, TO_CHAR );
      break;
   case ITEM_AMMO:
      act( AT_ACTION, "$n draws some ammo cells from $p.", ch, obj, NULL, TO_ROOM );
      act( AT_ACTION, "You draw some ammo cells from $p.", ch, obj, NULL, TO_CHAR ); 
      break;
   case ITEM_BATTERY:
      act( AT_ACTION, "$n draws some battery charges from $p.", ch, obj, NULL, TO_ROOM );
      act( AT_ACTION, "You draw some battery charges from $p.", ch, obj, NULL, TO_CHAR ); 
      break;
   case ITEM_BOLT:
      act( AT_ACTION, "$n draws some energy bolts from $p.", ch, obj, NULL, TO_ROOM );
      act( AT_ACTION, "You draw some energy bolts from $p.", ch, obj, NULL, TO_CHAR );
      break;
   case ITEM_FUELCELL:
      act( AT_ACTION, "$n draws some fuel cells from $p.", ch, obj, NULL, TO_ROOM );
      act( AT_ACTION, "You draw some fuel cells from $p.", ch, obj, NULL, TO_CHAR );
      break;
   case ITEM_FLECHETTE:
      act( AT_ACTION, "$n draws some cased rounds from $p.", ch, obj, NULL, TO_ROOM );
      act( AT_ACTION, "You draw some cased rounds from $p.", ch, obj, NULL, TO_CHAR );
      break;
   }
}

void do_bombard( CHAR_DATA *ch, char *argument )
{
   OBJ_DATA        * weapon, *bomb;
   char              arg[MAX_INPUT_LENGTH];
   char              arg2[MAX_INPUT_LENGTH];
   char              arg3[MAX_INPUT_LENGTH];
   sh_int            dir, new_dir, dist = 1;
   sh_int            max_dist = 3;
   EXIT_DATA       * pexit;
   ROOM_INDEX_DATA * was_in_room;
   ROOM_INDEX_DATA * to_room;
   ROOM_INDEX_DATA * watched;
   CHAR_DATA       * victim;
   int               chance;
   ch_ret            dummy;
   char              buf[MAX_STRING_LENGTH];
   bool              pfound = FALSE;
   bool              watching = FALSE;
   int sn, type;


   if ( IS_SET( ch->in_room->room_flags, ROOM_SAFE ) )
   {
       set_char_color( AT_MAGIC, ch );
       send_to_char( "You'll have to do that elsewhere.\n\r", ch );
       return;
   }

   if( ch->watching )
   {
      watched = ch->watching;
      watching = TRUE;
   }

/* Place code for finding weapon here.
 Syntax: bombard <weapon> direction <distance>
 */

   argument = one_argument( argument, arg );
   argument = one_argument( argument, arg2 );
   argument = one_argument( argument, arg3 );
   weapon = get_obj_wear( ch, arg );
   if( weapon == NULL )
   {
      send_to_char( "Weapon is not being worn.\n\r", ch );
      return;
   }
   if( weapon->item_type != ITEM_GRENADE_LAUNCHER )
   {
      send_to_char( "You can't bombard with that.\n\r", ch );
      return;
   }
   if(  IS_SET(weapon->value[1], CONT_CLOSED) )
   {
      send_to_char( "Open it up, unless you want to bombard yourself.\n\r", ch );
      return;
   }
   if( weapon->first_content == NULL )
   {
      send_to_char( "It isn't loaded.\n\r", ch );
      return;
   }
   bomb = weapon->first_content;
   max_dist = UMIN( 3, weapon->value[4] );
   if ( ( dir = get_door( arg2 ) ) == -1 )
   {
     send_to_char( "Syntax: bombard <weapon> <dir> <distance(optional)>\n\r", ch );
     return;
   }

   if( is_number( arg3) )
      dist = atoi(arg3);
   else
      dist = 1;
   dist = URANGE( 1, dist, max_dist );

   if ( ( pexit = get_exit( ch->in_room, dir ) ) == NULL )
   {
     send_to_char( "Are you expecting to fire through a wall!?\n\r", ch );
     return;
   }

   if ( IS_SET( pexit->exit_info, EX_CLOSED ) )
   {
     send_to_char( "Are you expecting to fire through a door!?\n\r", ch );
     return;
   }

   /* This should be remodelled to find the appropriate room instead of a target.
    */
   to_room = pexit->to_room;

   for ( ; dist > 0; dist-- )
   {
       if( IS_SET( pexit->exit_info, EX_CLOSED ) )
           break;
       if( !pexit->to_room )
           break;
       
       if ( pexit->distance > 1 )
          to_room = generate_exit( ch->in_room , &pexit );
       else
          to_room = pexit->to_room;
       if ( to_room == NULL ) /* this covers if generate_exit did not work */
          to_room = pexit->to_room;

       if ( ( pexit = get_exit( to_room, dir ) ) == NULL )
          break;
   }
   if( to_room == NULL )
   {
      send_to_char( "You have run into an unexpected error, please contact the staff.\n\r", ch );
      return;
   }


    /* Safe room check 
     * although there shouldn't be any left.
     * -Lajos 
     */
    if ( IS_SET(to_room->room_flags, ROOM_SAFE ) )
    {
        set_char_color( AT_MAGIC, ch );
        send_to_char( "You can't bombard that area.\n\r", ch );
        return;
    }

    chance = get_skill_percent(ch, gsn_bombard);

    if( number_percent() > chance )
    {
        send_to_char( "You fumble the controls, and fail to fire the device.\n\r", ch );
        learn_from_failure( ch, gsn_bombard );
        return;
    }
    switch ( dir )
    {
        case 0:
        case 1:
           new_dir = dir + 2;
           break;
        case 2:
        case 3:
           new_dir = dir - 2;
           break;
        case 4:
        case 7:
           new_dir = dir + 1;
           break;
        case 5:
        case 8:
           new_dir = dir - 1;
           break;
        case 6:
           new_dir = dir + 3;
           break;
        case 9:
           new_dir = dir - 3;
           break;
    }
    separate_obj( bomb );
    if ( bomb->armed_by)
        STRFREE ( bomb->armed_by );
    if( !IS_NPC(ch) )
        bomb->armed_by = STRALLOC ( ch->name );
    else
        bomb->armed_by = STRALLOC( "reserved" );
    if( IS_OBJ_STAT( bomb, ITEM_INVENTORY ) )
       REMOVE_BIT( bomb->extra_flags, ITEM_INVENTORY );
    bomb->value[5] = 1; /* the arming mechanism */
    if( !bomb->value[4] )
       bomb->value[4] = 1;

    was_in_room = ch->in_room;
    char_from_room( ch );
    char_to_room( ch, to_room );
    obj_from_obj( bomb );
    obj_to_room ( bomb, to_room );
    sprintf( buf , "A $p flies in from the %s.", dir_name[new_dir] );
    act( AT_ACTION, buf , ch, bomb, NULL, TO_ROOM );
    char_from_room( ch );
    char_to_room( ch, was_in_room );
    if( watching )
       start_watching( ch, watched );
    sprintf( buf,  "You point $p %s and let a $P fly.", dir_name[dir] );
    act( AT_ACTION, buf, ch, weapon, bomb, TO_CHAR );
    sprintf( buf, "$n points $p %s and lets a $P fly.", dir_name[dir] );
    act( AT_ACTION, buf, ch, weapon, bomb, TO_ROOM );
    check_speedload( ch, weapon );
    explode( bomb );
    learn_from_success( ch, gsn_bombard );
}

int check_reflexes( CHAR_DATA *ch ) 
{
    int bonus = 0;
    int combat_level;
    int force_level; 

    if( IS_NPC( ch) )
       return 0;

    if( knows_skill(ch, gsn_combat_reflexes) )
    {
       combat_level = ch->skill_level[skill_table[gsn_combat_reflexes]->guild];
       bonus += UMIN(1, (get_skill_percent(ch, gsn_combat_reflexes)*combat_level)/1000 );
    }
    if( knows_skill(ch, gsn_force_reflexes) )
    {
       force_level  = ch->skill_level[skill_table[gsn_force_reflexes]->guild];
       bonus += UMIN(1, (get_skill_percent(ch, gsn_force_reflexes)*force_level)/1000 );
    }
    return bonus;
}

void improve_reflexes( CHAR_DATA *ch, bool success ) 
{
    if( IS_NPC(ch) )
        return;

    if( success ) 
    {
        learn_from_success( ch, gsn_combat_reflexes );
        learn_from_success( ch, gsn_force_reflexes );
    }
    else
    {
        learn_from_failure( ch, gsn_combat_reflexes );
        learn_from_failure( ch, gsn_force_reflexes );
    }
}
