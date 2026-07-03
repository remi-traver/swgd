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
*	    Misc module for general commands: not skills or spells	   *
****************************************************************************
* Note: Most of the stuff in here would go in act_obj.c, but act_obj was   *
* getting big.								   *
****************************************************************************/

#include <sys/types.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "mud.h"

extern int	top_exit;

extern bool    is_wizvis        args( ( CHAR_DATA *ch , CHAR_DATA *victim ) );

extern char *race_flags[];
extern char *attribute_abbrev[MAX_ATTRIBUTE];
RACE_DATA   *race_table   [MAX_RACE];
static  OBJ_DATA *      rgObjNest       [MAX_NEST];
extern int get_langflag( char *flag );

#if defined(KEY)
#undef KEY
#endif

#define KEY( literal, field, value )                                    \
                                if ( !str_cmp( word, literal ) )        \
                                {                                       \
                                    field  = value;                     \
                                    fMatch = TRUE;                      \
                                    break;                              \
                                }

char *flag_genders( int bitvector );
void set_basic_racial_stats( CHAR_DATA *ch );
bool home_within_range( HOME_DATA *original, int lo, int hi );
RACE_DATA *get_race_by_name( char *name );
RACE_DATA *get_race_by_sn( int sn );
bool check_detonator_range( OBJ_DATA *detonator, OBJ_DATA *grenade );
OBJ_DATA *find_ammo_loader( OBJ_DATA *loader, OBJ_DATA *weapon, int type );
bool check_speedload( CHAR_DATA *ch, OBJ_DATA *weapon );
sh_int get_ammo_type( OBJ_DATA *weapon );
bool race_restricted( int race, int wearloc ); 

void do_disabled (CHAR_DATA *ch, char *argument )
{
        send_to_char( "&RThis command is currently disabled!!!\n\r&w", ch);
	return;
}

void do_buyhome( CHAR_DATA *ch, char *argument )
{
     ROOM_INDEX_DATA *room;
     AREA_DATA *pArea;
     HOME_DATA *home;

     if ( !ch->in_room )
         return;

     if ( IS_NPC(ch) || !ch->pcdata )
         return;

     room = ch->in_room;

 
     if ( !IS_SET( room->room_flags , ROOM_EMPTY_HOME ) )
     {
         send_to_char( "&RThis room isn't for sale!\n\r&w", ch);
         return;
     }

     home = get_home_by_vnum( ch->in_room->vnum );
     if( !home )
     {
         send_to_char("&RThis room isn't for sale!\n\r&w", ch );
         return;
     }
     if ( ch->gold < 100000 )
     {
         send_to_char( "&RThis room costs 100000 credits you don't have enough!\n\r&w", ch);
         return;
     }

     if ( argument[0] == '\0' )
     {
           send_to_char( "Set the home name.  A very brief single line room description.\n\r", ch );
           send_to_char( "Usage: Buyhome <Home Name>\n\r", ch );
           return;
     }
     buy_home( ch, home, argument );
     ch->plr_home = home;
     ch->gold -= 100000;
     do_save( ch , "" );

}


void do_sellhome( CHAR_DATA *ch, char *argument )
{
     ROOM_INDEX_DATA *room;
     HOME_DATA *home;

     if ( !(room = ch->in_room ))
         return;

     if ( IS_NPC(ch) || !ch->pcdata )
         return;

     if( !IS_SET( room->room_flags, ROOM_PLR_HOME ) )
     {
        send_to_char( "&RThis room isn't owned.&w\n\r", ch );
        return;
     }
     home = get_home_by_vnum( ch->in_room->vnum );

     if( !home )
     {
        send_to_char( "You cannot sell this room. If you believe this is an error contact administration.\n\r", ch );
        return;
     }
/*
     if( ch->plr_home != NULL )
     {
        if( home != ch->plr_home )
        {
           send_to_char( "This isn't your home.\n\r", ch );
           return;
        }
     }     
  */
     if( str_cmp( home->player, ch->name ) )
     {
         send_to_char( "This isn't your home.\n\r", ch );
         return;
     }
   ch->gold += 50000;
   if( home == ch->plr_home )
       ch->plr_home = NULL;
   sell_home( home );
   do_save( ch , "" );
}

/* Sumit cool added by Ezekiel
*/

void do_lagout( CHAR_DATA *ch, char *argument )
{

	CHAR_DATA *victim;
	char arg1[MAX_STRING_LENGTH];
	int x;

	argument = one_argument(argument, arg1);

	if (arg1[0] == '\0')
	{
		send_to_char("Syntax: Lagout <victim> <amount>\n\r", ch);
		return;
	}

	if ((victim = get_char_world(ch, arg1)) == NULL)
	{
		send_to_char("They're not here.\n\r", ch);
		return;
	}

    if (IS_IMMORTAL(victim) )
   {
     send_to_char( "&RYou are NOT lagging out an immortal!\n\r", ch );
     return;
   }

	if ((x = atoi(argument)) <= 0)
	{
		send_to_char("So your giving them 0 lag?\n\r", ch);
		return;
	}

	if (x > 1000)
	{
		send_to_char("That # is too high.\n\r", ch);
		return;
	}

	send_to_char("Time for Mr. Bilbo Laggins to pay you a visit.\n\r", victim);
	WAIT_STATE(victim, x);
	send_to_char("Lag Applied!!!\n\r", ch);
	return;
}

void do_clone( CHAR_DATA *ch, char *argument )
{
     long credits, bank;
     char clanname[MAX_STRING_LENGTH];
     char bestowments[MAX_STRING_LENGTH];
     int flags;
     int status, qp, clanlevel;
     ROOM_INDEX_DATA *home;
     int return_vnum = 2130;
     ROOM_INDEX_DATA *after_clone;
     int datajack = FALSE;


     if ( IS_NPC(ch) )
     {
       ch_printf( ch, "Yeah right!\n\r" );
       return;
     }

     if( (ch->in_room->vnum != 2137 ) )
     {
       ch_printf( ch, "You can't do that here!\n\r" );
       return;
     } 
     after_clone = get_room_index( 2130 );
     if ( NOT_AUTHED(ch) )
     {
       send_to_char("You cannot clone until you have been authorized by a player or an immortal!\n\r", ch);
       return;
     }
     
     ch_printf( ch, "&WWith a monotonous beep the Emdee continues.\n");
     ch_printf( ch, "&WAn R2 approaches and illuminates the area in electric light, washing over your figure.\n");
     ch_printf( ch, "&WThe Emdee harvests the sample into a collection vial and deposits it into a spinning rack.\n\r\n\r" );
      
     if ( !IS_IMMORTAL(ch) )
     {  
       char_from_room( ch );
       char_to_room( ch, after_clone );
     }    
     flags   = ch->act;
     REMOVE_BIT( ch->act, PLR_KILLER );
     credits = ch->gold;
     ch->gold = 0;   
     bank = ch->pcdata->bank;
     ch->pcdata->bank = 0;
     status = ch->pcdata->status;
     ch->pcdata->status = 0;
     clanlevel = ch->pcdata->clanlevel;
     ch->pcdata->clanlevel = 0;
     qp = ch->pcdata->quest_curr;
     ch->pcdata->quest_curr = 0;
     datajack = IS_SET( ch->pcdata->flags, PCFLAG_DATAJACK ) ? TRUE 
                                                             : FALSE;
     REMOVE_BIT( ch->pcdata->flags, PCFLAG_DATAJACK );

     if ( ch->pcdata->clan_name && ch->pcdata->clan_name[0] != '\0' )
     {
         strcpy( clanname, ch->pcdata->clan_name);
         STRFREE( ch->pcdata->clan_name );
         ch->pcdata->clan_name = STRALLOC( "" );
         strcpy( bestowments, ch->pcdata->bestowments);
         DISPOSE( ch->pcdata->bestowments );
         ch->pcdata->bestowments = str_dup( "" );
         save_clone(ch);
         STRFREE( ch->pcdata->clan_name );
         ch->pcdata->clan_name = STRALLOC( clanname );
         DISPOSE( ch->pcdata->bestowments );
         ch->pcdata->bestowments = str_dup( bestowments );
     } 
     else
       save_clone( ch );

     ch->pcdata->status = status;
     ch->gold = credits;
     ch->pcdata->bank = bank;
     ch->act = flags;
     ch->pcdata->clanlevel = clanlevel;
     ch->pcdata->quest_curr = qp;
     if( datajack ) 
         SET_BIT( ch->pcdata->flags, PCFLAG_DATAJACK );

     if (!IS_IMMORTAL(ch) && !IS_NEWBIE(ch))
     {  
        char_from_room( ch );
        char_to_room( ch, get_room_index( 2138 ) );     
     }

     ch_printf( ch, "\n\r&WThe R2 beeps impatiently at you as it begins scanning the next patient.\n\r" );
     ch_printf( ch, "&WSomewhere out there, there is another you. Think about that.\n\r\n\r" );
     ch_printf( ch, "&WYou have been succesfully cloned.\n\r" );
     
     ch->hit--;
}

/* For remote detonations */
void do_trigger( CHAR_DATA *ch, char *argument )
{
   OBJ_DATA *obj;
   OBJ_DATA *bomb;
   char arg[MAX_INPUT_LENGTH];
   char argd[MAX_INPUT_LENGTH];
   int trigger_location, x;
   int chance;
    
   if (!IS_NPC(ch) &&  !knows_skill(ch, gsn_detonators) )
   {
      ch_printf( ch, "You have no idea how to do that.\n\r" );
      return;
   }
   chance = IS_NPC(ch) ? 100
                       : get_skill_percent(ch, gsn_detonators);

   argument = one_argument( argument, argd );
   argument = one_argument( argument, arg );

   obj = get_obj_wear( ch, argd );
   if( !is_number( arg ) )
      trigger_location = -1;
   else
      trigger_location = atoi( arg );

   obj = obj == NULL ? get_obj_carry( ch, argd )
                     : obj;
   if ( !obj )
   {
      ch_printf( ch, "Trigger what?\n\r" );
      return;
   }

   if( obj->item_type != ITEM_DETONATOR ) 
   {
      ch_printf( ch, "You can only trigger detonators.\n\r" );
      return;
   }

   if( obj->value[5] <= 0 )
   {
      ch_printf( ch, "This detonator is not rigged to any explosives.\n\r" );
      return;
   }
   if( obj->value[5] && obj->first_triggered == NULL )
   {
      ch_printf( ch, "The detonator's explosives must have already been destroyed.\n\r" );
      obj->value[5] = 0;
      return;
   }

   /* Value 4 will be the detonator's trigger type special. For now, 1 will represent all explosives 
    * -Lajos
    */
   if( obj->value[4] != 1 ) 
   {
      if( trigger_location <= 0 )
      {
         ch_printf( ch, "You need to specify which explosive to trigger.\n\r" );
         return;
      }
      x = 0;
      bomb = obj->first_triggered;

      while( bomb != NULL )
      {
         x++;
         if( x == trigger_location )
            break;
         bomb = bomb->next_triggered;
      }

      if( !bomb )
      {
         ch_printf( ch, "You need to specify which explosive to trigger.\n\r" );
         return;
      }
   }
   ch_printf( ch, "You press the button on %s.\n\r", obj->short_descr );
   act( AT_PLAIN, "$n depresses a button on $p.", ch, obj, NULL, TO_ROOM );

   if( number_percent() < chance )
   {
      learn_from_success( ch, gsn_detonators );
      if( obj->value[4] == 1 )
      {
         while( ( bomb = obj->last_triggered) != NULL )
         {
            if( obj_extracted( bomb ) )
                continue;
            if( check_detonator_range( obj, bomb ) )
            {
               if( ch->in_room == bomb->in_room || bomb->carried_by == ch )
               {
                   if( IS_SET( bomb->value[4], TRIGGER_SAFELINK ) ) /* Lucky son of a bitch */
                   {
                       act( AT_RED, "$p flashes a red signal.", ch, bomb, NULL, TO_ROOM );
                       act( AT_RED, "$p flashes a red signal.", ch, bomb, NULL, TO_CHAR );
                   }
                   else
                       explode( bomb );
               }
               else
                   explode( bomb );
            }
            else
            {
                UNLINK(bomb, obj->first_triggered, obj->last_triggered, next_triggered, prev_triggered);
                bomb->value[5] = 0;
            }
         }
      }
      else
      {
         if( !obj_extracted( bomb ) )
         {
            if( check_detonator_range( obj, bomb ) )
            {
               if( ch->in_room == bomb->in_room || bomb->carried_by == ch )
               {
                   if( IS_SET( bomb->value[4], TRIGGER_SAFELINK ) ) /* Lucky son of a bitch */
                   {
                       act( AT_RED, "$p flashes a red signal.", ch, bomb, NULL, TO_ROOM );
                       act( AT_RED, "$p flashes a red signal.", ch, bomb, NULL, TO_CHAR );
                   }
                   else
                       explode( bomb );
               }
               else
                   explode( bomb );
            }
            else
            {
                UNLINK(bomb, obj->first_triggered, obj->last_triggered, next_triggered, prev_triggered);
                bomb->value[5] = 0;
            }
         }
      }
   }
   else
      learn_from_failure( ch, gsn_detonators );
   return;
}

void do_arm( CHAR_DATA *ch, char *argument )
{
    OBJ_DATA *obj;
    char  logbuf[MAX_STRING_LENGTH];
    sh_int chance;
    char arg[MAX_INPUT_LENGTH];
    char argd[MAX_INPUT_LENGTH];
    OBJ_DATA *detonator;

    argument = one_argument( argument, argd );
    argument = one_argument( argument, arg );

    if (!IS_NPC(ch) &&  !knows_skill( ch, gsn_grenades) )
    {
      ch_printf( ch, "You have no idea how to do that.\n\r" );
      return;
    }
    chance = IS_NPC(ch) ? 100 
                        : get_skill_percent(ch, gsn_grenades); 
    obj = get_obj_wear( ch, argd );
    
    if ( !obj )
    {
       ch_printf( ch, "You don't have that equipped.\n\r" );
       return;
    }
    if( obj->item_type != ITEM_GRENADE )
    {
       ch_printf( ch, "That isn't a grenade.\n\r" );
       return;
    }
    if( obj->value[5] != 0 )
    {
       ch_printf( ch, "Its already armed.\n\r" );
       return;
    }
    detonator = get_obj_carry( ch, arg);
    if( IS_SET( obj->value[4], TRIGGER_REMOTE) )
    {
       if( detonator == NULL )
       {
          ch_printf( ch, "That device requires a detonator.\n\r" );
          return;
       }
       if( detonator->item_type != ITEM_DETONATOR )
       {
          ch_printf( ch, "That's not a detonator.\n\r" );
          return;
       }
       if( detonator->value[5] >= detonator->value[0] )
       {
          ch_printf( ch, "That detonator is already wired to too many devices.\n\r" );
          return;
       }

       if( !IS_NPC(ch) && !knows_skill(ch, gsn_detonators) )
       {
          ch_printf( ch, "You have no idea how to use a detonator.\n\r" );
          return;
       }
       chance = IS_NPC(ch) ? 100
                           : (chance + get_skill_percent(ch, gsn_detonators)) / 2;
    }
    if( !IS_NPC(ch) )
    {
       if(number_percent() > chance )
       {
          ch_printf(ch, "You can't seem to arm the device properly.\n\r" );
          learn_from_failure(ch, gsn_grenades);
          if( IS_SET( obj->value[4], TRIGGER_REMOTE ) )
             learn_from_failure(ch, gsn_detonators);
          return;
       }
    }
    
    if ( obj->armed_by)
        STRFREE ( obj->armed_by ); 
    if( !IS_NPC(ch) )
        obj->armed_by = STRALLOC ( ch->name );
    else
        obj->armed_by = STRALLOC( "reserved" );
    if( IS_OBJ_STAT( obj, ITEM_INVENTORY ) )
       REMOVE_BIT( obj->extra_flags, ITEM_INVENTORY );

    ch_printf( ch, "You arm %s.\n\r", obj->short_descr );
    act( AT_PLAIN, "$n arms $p.", ch, obj, NULL, TO_ROOM );
    sound_to_room( ch->in_room , "!!SOUND(grenade.wav P=100 V=100)" );
    if( !IS_NPC(ch) )
    {
       sprintf( logbuf , "%s has armed %s in room room %d." , ch->name, obj->short_descr, ch->in_room->vnum);
       log_string( logbuf );
       learn_from_success( ch , gsn_grenades );  
       if( IS_SET( obj->value[4], TRIGGER_REMOTE ) )
          learn_from_success(ch, gsn_detonators);
    }
    obj->value[5] = 1; /* Mark it as armed */
    /* Make sure the grenade has at least one method of exploding while armed. */
    if( !obj->value[4] )
       obj->value[4] = 1; /* This is the timed trigger by default */
    else
    if( !IS_SET( obj->value[4], TRIGGER_KILLJOY ) && !IS_SET( obj->value[4], TRIGGER_SENSITIVE ) 
     && !IS_SET( obj->value[4], TRIGGER_REMOTE ) && !IS_SET( obj->value[4], TRIGGER_PROXIMITY ) ) 
        SET_BIT( obj->value[4], TRIGGER_TIMED );
    if( IS_SET( obj->value[4], TRIGGER_TIMED ) )
       obj->timer = 1;
    if( IS_SET( obj->value[4], TRIGGER_KILLJOY ) && !IS_SET( obj->value[4], TRIGGER_SAFETY ) && !IS_SET( obj->value[4], TRIGGER_SAFELINK ) )
       explode( obj );
    if( IS_SET( obj->value[4], TRIGGER_REMOTE ) )
    {
       obj->detonator = detonator;
       detonator->value[5] = detonator->value[5] < 0 ? 1
                                                     : detonator->value[5] + 1;
       LINK( obj, detonator->first_triggered, detonator->last_triggered, next_triggered, prev_triggered );
    }  
    return;
}

/* New ammo function, hope it works... */
void do_ammo( CHAR_DATA *ch, char *argument )
{
    OBJ_DATA *wield;
    OBJ_DATA *obj, *ammo;
    bool checkammo = FALSE;
    int item_type = -1;
    obj = NULL;
    wield = get_eq_char( ch, WEAR_WIELD );
    if (wield)
    {
       obj = get_eq_char( ch, WEAR_DUAL_WIELD );
       if (!obj) 
          obj = get_eq_char( ch, WEAR_HOLD );
    } 
    else 
    { 
      wield = get_eq_char( ch, WEAR_HOLD );
      obj = NULL;
    } 
    
    if (!wield || wield->item_type != ITEM_WEAPON )
    {
        send_to_char( "&RYou don't seem to be holding a weapon.\n\r&w", ch);
        return; 
    }
    if( !uses_ammo( wield ) )
    {
        send_to_char( "&RYou can't load that.\n\r&w", ch );
        return;
    }

    if( wield->value[3] < 0 || wield->value[3] > top_weapon )
    {
       send_to_char( "&RYou can't load that.\n\r&w", ch );
       return;
    }
    switch( weapons_table[wield->value[3]]->type ) /* See if you can load what they're holding first */
    {
    default: 
       send_to_char( "&RYou can't load that.\n\r&w", ch );
       return;
    case FWEAPON_AXE:
    case FWEAPON_BLADE:
    case FWEAPON_LIGHTSABER:
    case FWEAPON_WHIP:
    case FWEAPON_BLUDGEON:
    case FWEAPON_SWORD:
    case FWEAPON_SPEAR:
       item_type = ITEM_BATTERY;
       if( obj && obj->item_type == ITEM_BATTERY )
       {
          if( wield->value[4] > 0 )
             unload_message( ch, wield );
          load_weapon( ch, wield, obj );
          return;
       }       
       break;
    case FWEAPON_BLASTER:
       item_type = ITEM_AMMO;
       if( obj && obj->item_type == ITEM_AMMO && obj->value[0] <= wield->value[5] )
       {
          if( wield->value[4] > 0 )
             unload_message( ch, wield );
          load_weapon( ch, wield, obj );
          return;
       }
       break;
    case FWEAPON_SLUGTHROWER:
       item_type = ITEM_SLUGAMMO;
       if( obj && obj->item_type == ITEM_SLUGAMMO && obj->value[0] <= wield->value[5] && obj->value[1] == wield->value[2] )
       {
          if( wield->value[4] > 0 )
             unload_message( ch, wield );
          load_weapon( ch, wield, obj );
          return;
       }
       break;
    case FWEAPON_FLAMETHROWER: 
       item_type = ITEM_FUELCELL;
       if( obj && obj->item_type == ITEM_FUELCELL && obj->value[0] <= wield->value[5] )
       {
          if( wield->value[4] > 0 )
             unload_message( ch, wield );
          load_weapon( ch, wield, obj );
          return;
       }
       break;
    case FWEAPON_BOWCASTER:
       item_type = ITEM_BOLT;
       if( obj && obj->item_type == ITEM_BOLT && obj->value[0] <= wield->value[5] )
       {
          if( wield->value[4] > 0 )
             unload_message( ch, wield );
          load_weapon( ch, wield, obj );
          return;
       }
       break;
    case FWEAPON_FLECHETTE: 
       item_type = ITEM_FLECHETTE;
       if( obj && obj->item_type == ITEM_FLECHETTE && obj->value[0] <= wield->value[5] )
       {
         if( wield->value[4] > 0 )
            unload_message( ch, wield );
         load_weapon( ch, wield, obj );
         return;
       }
       break;
    }

    for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
    {
      if ( obj->item_type == item_type)
      {
         if ( obj->value[0] > wield->value[5] && item_type != ITEM_BATTERY )
            continue;
         if( item_type == ITEM_SLUGAMMO && obj->value[1] != wield->value[2] )
            continue;
         checkammo = TRUE;
         break;                           
      }
      else if( obj->item_type == ITEM_SPEED_LOADER )
      {
         ammo = find_ammo_loader( obj, wield, item_type );
         if( ammo != NULL )
         {
            checkammo = TRUE;
            obj = ammo;
            break;
         }
      }
    }
    if (!checkammo)
    {
      send_to_char( "&RYou don't seem to have any acceptable ammunition.\n\r&w", ch);
      return;
    }
    if( wield->value[4] > 0 )
       unload_message( ch, wield );
    load_weapon( ch, wield, obj );
    return;
}

void do_setblaster( CHAR_DATA *ch, char *argument )
{
   OBJ_DATA *wield;
   OBJ_DATA *wield2;
 
   wield = get_eq_char( ch, WEAR_WIELD );
   if( wield && wield->value[3] >= top_weapon )
      wield = NULL;
   if( wield && !( wield->item_type == ITEM_WEAPON && weapons_table[wield->value[3]]->type == FWEAPON_BLASTER ) )
      wield = NULL;
   wield2 = get_eq_char( ch, WEAR_DUAL_WIELD );
   if( wield2 && wield2->value[3] >= top_weapon )
      wield2 = NULL;
   if( wield2 && !( wield2->item_type == ITEM_WEAPON && weapons_table[wield2->value[3]]->type == FWEAPON_BLASTER ) )
      wield2 = NULL;
   
   if ( !wield && !wield2 )
   {
      send_to_char( "&RYou don't seem to be wielding a blaster.\n\r&w", ch);
      return;
   }
   
   if ( argument[0] == '\0' )
   {
      send_to_char( "&RUsage: setblaster <full|high|normal|half|low|stun>\n\r&w", ch);
      return;
   }
   
   if ( wield )
     act( AT_PLAIN, "$n adjusts the settings on $p.", ch, wield, NULL, TO_ROOM );
  
   if ( wield2 )
    act( AT_PLAIN, "$n adjusts the settings on $p.", ch, wield2, NULL, TO_ROOM );
          
   if ( !str_cmp( argument, "full" ) )
   {
      if (wield)
      {
        wield->blaster_setting = BLASTER_FULL;
        send_to_char( "&YWielded blaster set to FULL Power\n\r&w", ch);
      }
      if (wield2)
      {
        wield2->blaster_setting = BLASTER_FULL;
        send_to_char( "&YDual wielded blaster set to FULL Power\n\r&w", ch);
      }
      return;
   } 
   if ( !str_cmp( argument, "high" ) )
   {
      if (wield)
      {
        wield->blaster_setting = BLASTER_HIGH;
        send_to_char( "&YWielded blaster set to HIGH Power\n\r&w", ch);
      }
      if (wield2)
      {
        wield2->blaster_setting = BLASTER_HIGH;
        send_to_char( "&YDual wielded blaster set to HIGH Power\n\r&w", ch);
      }
      return;
   } 
   if ( !str_cmp( argument, "normal" ) )
   {
      if (wield)
      {
        wield->blaster_setting = BLASTER_NORMAL;
        send_to_char( "&YWielded blaster set to NORMAL Power\n\r&w", ch);
      }
      if (wield2)
      {
        wield2->blaster_setting = BLASTER_NORMAL;
        send_to_char( "&YDual wielded blaster set to NORMAL Power\n\r&w", ch);
      }
      return;
   } 
   if ( !str_cmp( argument, "half" ) )
   {
      if (wield)
      {
        wield->blaster_setting = BLASTER_HALF;
        send_to_char( "&YWielded blaster set to HALF Power\n\r&w", ch);
      }
      if (wield2)
      {
        wield2->blaster_setting = BLASTER_HALF;
        send_to_char( "&YDual wielded blaster set to HALF Power\n\r&w", ch);
      }
      return;
   } 
   if ( !str_cmp( argument, "low" ) )
   {
      if (wield)
      {
        wield->blaster_setting = BLASTER_LOW;
        send_to_char( "&YWielded blaster set to LOW Power\n\r&w", ch);
      }
      if (wield2)
      {
        wield2->blaster_setting = BLASTER_LOW;
        send_to_char( "&YDual wielded blaster set to LOW Power\n\r&w", ch);
      }
      return;
   } 
   if ( !str_cmp( argument, "stun" ) )
   {
      if (wield)
      {
        wield->blaster_setting = BLASTER_STUN;
        send_to_char( "&YWielded blaster set to STUN\n\r&w", ch);
      }
      if (wield2)
      {
        wield2->blaster_setting = BLASTER_STUN;
        send_to_char( "&YDual wielded blaster set to STUN\n\r&w", ch);
      }
      return;
   } 
   else
     do_setblaster( ch , "" );

}

void do_use( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    char argd[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    OBJ_DATA *device;
    OBJ_DATA *obj;
    ch_ret retcode;
    int chance;

    argument = one_argument( argument, argd );
    argument = one_argument( argument, arg );
    
    if ( !str_cmp( arg , "on" ) )
       argument = one_argument( argument, arg );
    
    if ( argd[0] == '\0' )
    {
	send_to_char( "Use what?\n\r", ch );
	return;
    }

/*
    if ( ( device = get_eq_char( ch, WEAR_HOLD ) ) == NULL ||
       !nifty_is_name(argd, device->name) )
    {
        do_takedrug( ch , argd );    
	return;
    }
  */

    if( (device = get_obj_wear( ch, argd) ) == NULL )
         device = get_obj_carry( ch, argd );
  
    if( device == NULL )
    {
        send_to_char( "You do not have that item.\n\r", ch );
        return;
    }

    if ( device->item_type == ITEM_SPICE )
    {
        do_takedrug( ch , argd );
        return;
    }
 
    if( device->wear_loc == WEAR_NONE )
    {
        send_to_char( "You must equip the device first.\n\r", ch );
        return;
    }
   
    if ( device->item_type != ITEM_DEVICE )
    {
	send_to_char( "You can't figure out what it is your supposed to do with it.\n\r", ch );
	return;
    }
    
    if ( device->value[2] <= 0 )
    {
        send_to_char( "It has no more charge left.", ch);
        return;
    }

    chance = IS_NPC(ch) ? ch->top_level
                        : get_skill_percent(ch, gsn_electronics);

    if( chance == 0 )
    {
       send_to_char( "You have absolutely no idea how to use this device.\n\r", ch );
       return;
    }

    obj = NULL;
    if ( arg[0] == '\0' )
    {
	if ( ch->fighting )
	{
	    victim = who_fighting( ch );
	}
	else
	{
	    send_to_char( "Use on whom or what?\n\r", ch );
	    return;
	}
    }
    else
    {
	if ( ( victim = get_char_room ( ch, arg ) ) == NULL
	&&   ( obj    = get_obj_here  ( ch, arg ) ) == NULL )
	{
	    send_to_char( "You can't find your target.\n\r", ch );
	    return;
	}
    }

    if( number_percent() > chance )
    {
       send_to_char( "You fail to use the device properly.\n\r", ch );
       learn_from_failure( ch, gsn_electronics );
       return;
    }
    WAIT_STATE( ch, 1 * PULSE_VIOLENCE );

    if ( device->value[2] > 0 )
    {
        device->value[2]--;
	if ( victim )
	{
          if ( !oprog_use_trigger( ch, device, victim, NULL, NULL ) )
          {
	    act( AT_ACTION, "$n uses $p on $N.", ch, device, victim, TO_ROOM );
	    act( AT_ACTION, "You use $p on $N.", ch, device, victim, TO_CHAR );
          }
	}
	else
	{
          if ( !oprog_use_trigger( ch, device, NULL, obj, NULL ) )
          {
	    act( AT_ACTION, "$n uses $p on $P.", ch, device, obj, TO_ROOM );
	    act( AT_ACTION, "You use $p on $P.", ch, device, obj, TO_CHAR );
          }
	}

	retcode = obj_cast_spell( device->value[3], device->value[0], ch, victim, obj );
	if ( retcode == rCHAR_DIED || retcode == rBOTH_DIED )
	{
	   bug( "do_use: char died", 0 );
	   return;
	}
    }
    learn_from_success( ch, gsn_electronics );
    return;
}

void do_takedrug( CHAR_DATA *ch, char *argument )
{
    OBJ_DATA *obj;
    AFFECT_DATA af;
    int drug;
    int sn;
    
    if( IS_DROID( ch ) )
    {
       ch_printf( ch, "Your mechanical body would find drugs meaningless.\n\r" );
       return;
    }

    if ( argument[0] == '\0' || !str_cmp(argument, "") )
    {
	send_to_char( "Use what?\n\r", ch );
	return;
    }

    if ( (obj = find_obj(ch, argument, TRUE)) == NULL )
	return;


    if ( obj->item_type == ITEM_DEVICE )
    {
        send_to_char( "Try holding it first.\n\r", ch );
	return;
    }

    if ( obj->item_type != ITEM_SPICE )
    {
	act( AT_ACTION, "$n looks at $p and scratches $s head.", ch, obj, NULL, TO_ROOM );
	act( AT_ACTION, "You can't quite figure out what to do with $p.", ch, obj, NULL, TO_CHAR );
	return;
    }

    separate_obj( obj );
    if ( obj->in_obj )
    {
	act( AT_PLAIN, "You take $p from $P.", ch, obj, obj->in_obj, TO_CHAR );
	act( AT_PLAIN, "$n takes $p from $P.", ch, obj, obj->in_obj, TO_ROOM );
    }

    if ( ch->fighting && number_percent( ) > (get_curr_dex(ch) * 2 + 48) )
    {
	act( AT_MAGIC, "$n accidentally drops $p rendering it useless.", ch, obj, NULL, TO_ROOM );
	act( AT_MAGIC, "Oops... $p gets knocked from your hands rendering it completely useless!", ch, obj, NULL ,TO_CHAR );
    }
    else
    {
	if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
	{
	    act( AT_ACTION, "$n takes $p.",  ch, obj, NULL, TO_ROOM );
	    act( AT_ACTION, "You take $p.", ch, obj, NULL, TO_CHAR );
	}
        if ( IS_NPC(ch) )
        {
          extract_obj( obj );
          return;
        }

        drug = obj->value[0];
        
        WAIT_STATE( ch, PULSE_PER_SECOND/4 );
        
	gain_condition( ch, COND_THIRST, 1 );
	
	ch->pcdata->drug_level[drug] = UMIN(ch->pcdata->drug_level[drug]+obj->value[1] , 255);
	if ( ch->pcdata->drug_level[drug] >=255 
	     || ch->pcdata->drug_level[drug] > ( ch->pcdata->addiction[drug]+100 ) ) 
	{
	   act( AT_POISON, "$n sputters and gags.", ch, NULL, NULL, TO_ROOM );
	   act( AT_POISON, "You feel sick. You may have taken too much.", ch, NULL, NULL, TO_CHAR );
	     ch->mental_state = URANGE( 20, ch->mental_state + 5, 100 );
	     af.type      = gsn_poison;
	     af.location  = APPLY_INT;
	     af.modifier  = -5;
	     af.duration  = ch->pcdata->drug_level[drug];
	     af.bitvector = AFF_POISON;
	     affect_to_char( ch, &af );
	     ch->hit = 1;
        }
        sn = -1;
	switch (drug)
	{ 
	    default:
	    case SPICE_GLITTERSTIM:
	
	       sn=gsn_truesight;
	       if ( sn < MAX_SKILL && !IS_AFFECTED( ch, AFF_TRUESIGHT ) )
	       { 
	  	   af.type      = sn;
	  	   af.location  = APPLY_AC;
	  	   af.modifier  = -10;
	  	   af.duration  = URANGE( 1, ch->pcdata->drug_level[drug] - ch->pcdata->addiction[drug] ,obj->value[1] );
	  	   af.bitvector = AFF_TRUESIGHT;
	  	   affect_to_char( ch, &af );
	       }
	       break;
        
            case SPICE_CARSANUM:
            
               sn= gsn_sanctuary;
	       if ( sn < MAX_SKILL && !IS_AFFECTED( ch, AFF_SANCTUARY ) )
	       { 
	  	   af.type      = sn;
	  	   af.location  = APPLY_NONE;
	  	   af.modifier  = 0;
	  	   af.duration  = URANGE( 1, ch->pcdata->drug_level[drug] - ch->pcdata->addiction[drug] ,obj->value[1] );
	  	   af.bitvector = AFF_SANCTUARY;
	  	   affect_to_char( ch, &af );
	       }
	       break;
         
            case SPICE_RYLL:
            
	  	   af.type      = -1;
	  	   af.location  = APPLY_DEX;
	  	   af.modifier  = 1;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] - ch->pcdata->addiction[drug]) ,2*obj->value[1] );
	  	   af.bitvector = AFF_NONE;
	  	   affect_to_char( ch, &af );
	  	   
	  	   af.type      = -1;
	  	   af.location  = APPLY_HITROLL;
	  	   af.modifier  = 1;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
	  	   af.bitvector = AFF_NONE;
	  	   affect_to_char( ch, &af );
	  	   
	        break;
        
	    case SPICE_WEED:
		   af.type	= -1;
		   af.location = APPLY_HIT;
		   af.modifier = +250;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		   af.type	= -1;
		   af.location = APPLY_THIRST;
		   af.modifier = -10;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		   af.type	= -1;
		   af.location = APPLY_FULL;
		   af.modifier = -10;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		   af.type	= -1;
		   af.location = APPLY_MOVE;
		   af.modifier	= -50;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		   af.type	= -1;
		   af.location = APPLY_MENTALSTATE;
		   af.modifier	= +10;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		break;

	    case SPICE_OPIUM:
		   af.type	= -1;
		   af.location = APPLY_STR;
		   af.modifier = +10;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		   af.type	= -1;
		   af.location = APPLY_WIS;
		   af.modifier = -10;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		   af.type	= -1;
		   af.location = APPLY_MENTALSTATE;
		   af.modifier	= +10;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		break;

	    case SPICE_SPEED:
		   af.type	= -1;
		   af.location = APPLY_HIT;
		   af.modifier = -10;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] - ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		   af.type	= -1;
		   af.location = APPLY_MOVE;
		   af.modifier	= +1000;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] - ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		   af.type	= -1;
		   af.location = APPLY_MENTALSTATE;
		   af.modifier	= +10;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] - ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		break;

	    case SPICE_SHROOMS:

	  	   af.type      = -1;
	  	   af.location  = APPLY_AC;
	  	   af.modifier  = -10;
	  	   af.duration  = URANGE( 1, ch->pcdata->drug_level[drug] - ch->pcdata->addiction[drug] ,obj->value[1] );
	  	   af.bitvector = AFF_FLOATING;
	  	   affect_to_char( ch, &af );

		   af.type	= -1;
		   af.location = APPLY_MENTALSTATE;
		   af.modifier	= +100;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] - ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		   af.type	= -1;
		   af.location = APPLY_DRUNK;
		   af.modifier	= +100;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] - ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		   af.type	= -1;
		   af.location = APPLY_EMOTION;
		   af.modifier	= +100;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] - ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		break;

            case SPICE_ANDRIS:
     
	  	   af.type      = -1;
	  	   af.location  = APPLY_HIT;
	  	   af.modifier  = 10;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] - ch->pcdata->addiction[drug]) ,2*obj->value[1] );
	  	   af.bitvector = AFF_NONE;
	  	   affect_to_char( ch, &af );
	           
	           af.type      = -1;
	  	   af.location  = APPLY_CON;
	  	   af.modifier  = 1;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] - ch->pcdata->addiction[drug]) ,2*obj->value[1] );
	  	   af.bitvector = AFF_NONE;
	  	   affect_to_char( ch, &af );
	           
	       break;

	case SPICE_STEROIDS:
		   af.type	= -1;
		   af.location = APPLY_MENTALSTATE;
		   af.modifier	= +10;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		   af.type	= -1;
		   af.location = APPLY_HITROLL;
		   af.modifier	= +100;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

           	   af.type	= -1;
		   af.location = APPLY_DAMROLL;
		   af.modifier	= +100;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		   af.type	= -1;
		   af.location = APPLY_EMOTION;
		   af.modifier	= -80;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

  		   af.type	= -1;
		   af.location = APPLY_STR;
		   af.modifier	= +10;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		   af.type	= -1;
		   af.location = APPLY_WIS;
		   af.modifier	= -20;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );

		   af.type	= -1;
		   af.location = APPLY_INT;
		   af.modifier	= -20;
	  	   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   af.bitvector = AFF_NONE;
		   affect_to_char( ch, &af );


               break;

         case SPICE_SPACECOKE:                  

                   af.type	= 2016;
		   af.location  = APPLY_CON;
                   af.modifier  = +5;
                   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
                   affect_to_char(ch, &af );

                   af.type	= 2016;
                   af.location  = APPLY_MENTALSTATE;
		   af.modifier  = +100;
                   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
                   affect_to_char(ch, &af );

                   af.type 	= 2016;
                   af.location  = APPLY_HITROLL;
		   af.modifier  = +50;
                   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
                   affect_to_char(ch, &af );

                   af.type      = 2016; 
                   af.location  = APPLY_DEX;
                   af.modifier  = +30;
                   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
                   affect_to_char(ch, &af );        

                   af.type	= 2016;
		   af.location  = APPLY_HIT;
		   af.modifier  = +400;
                   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
 		   affect_to_char(ch, &af ); 

		   af.type 	= 2016;
		   af.location  = APPLY_DRUNK;
 		   af.modifier  = +40;
		   af.duration  = URANGE( 1, 2*(ch->pcdata->drug_level[drug] + ch->pcdata->addiction[drug]) ,2*obj->value[1] );
		   affect_to_char(ch, &af );	
	}
        	
    }
    if ( cur_obj == obj->serial )
      global_objcode = rOBJ_EATEN;
    extract_obj( obj );
    return;
}

void jedi_bonus( CHAR_DATA *ch )
{
   if ( number_range( 1 , 100 ) == 1 )
   { 
        ch->max_mana++;
   	send_to_char("&YThe force flows through you with a sense of complacence.\n\r", ch);
   	send_to_char("You feel as though you are wiser in the way of the Jedi.&w\n\r", ch);
   }
}

void sith_penalty( CHAR_DATA *ch )
{
   if ( number_range( 1 , 100 ) == 1 )
   { 
        ch->max_mana++ ;
   	send_to_char("&zYour power in the dark side grows.&w\n\r",ch);
        if ( !IS_NPC(ch) && IS_SET( ch->act, PLR_SOUND ) )
           send_to_char("!!SOUND(hate.wav P=100 V=100)\n\r", ch );
   }
}

/*
 * Fill a container
 * Many enhancements added by Thoric (ie: filling non-drink containers)
 */
#ifndef LIQUIDSYSTEM

void do_fill( CHAR_DATA *ch, char *argument )
{
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    OBJ_DATA *obj;
    OBJ_DATA *source;
    sh_int    dest_item, src_item1, src_item2, src_item3, src_item4;
    int       diff;
    bool      all = FALSE;

    argument = one_argument( argument, arg1 );
    argument = one_argument( argument, arg2 );

    /* munch optional words */
    if ( (!str_cmp( arg2, "from" ) || !str_cmp( arg2, "with" ))
    &&    argument[0] != '\0' )
	argument = one_argument( argument, arg2 );

    if ( arg1[0] == '\0' )
    {
	send_to_char( "Fill what?\n\r", ch );
	return;
    }

    if ( ms_find_obj(ch) )
	return;

    if ( ( obj = get_obj_carry( ch, arg1 ) ) == NULL )
    {
	send_to_char( "You do not have that item.\n\r", ch );
	return;
    }
    else
	dest_item = obj->item_type;

    src_item1 = src_item2 = src_item3 = src_item4 = -1;
    switch( dest_item )
    {
	default:
	  act( AT_ACTION, "$n tries to fill $p... (Don't ask me how)", ch, obj, NULL, TO_ROOM );
	  send_to_char( "You cannot fill that.\n\r", ch );
	  return;
	/* place all fillable item types here */
	case ITEM_DRINK_CON:
	  src_item1 = ITEM_FOUNTAIN;	src_item2 = ITEM_BLOOD;		break;
	case ITEM_HERB_CON:
	  src_item1 = ITEM_HERB;	src_item2 = ITEM_HERB_CON;	break;
	case ITEM_PIPE:
	  src_item1 = ITEM_HERB;	src_item2 = ITEM_HERB_CON;	break;
	case ITEM_CONTAINER:
	  src_item1 = ITEM_CONTAINER;	src_item2 = ITEM_CORPSE_NPC;
	  src_item3 = ITEM_CORPSE_PC;	src_item4 = ITEM_CORPSE_NPC;    break;
    }

    if ( dest_item == ITEM_CONTAINER )
    {
	if ( IS_SET(obj->value[1], CONT_CLOSED) )
	{
	    act( AT_PLAIN, "The $d is closed.", ch, NULL, obj->name, TO_CHAR );
	    return;
	}
	if ( get_obj_weight( obj ) / obj->count
	>=   obj->value[0] )
	{
	   send_to_char( "It's already full as it can be.\n\r", ch );
	   return;
	}
    }
    else
    {
	diff = obj->value[0] - obj->value[1];
	if ( diff < 1 || obj->value[1] >= obj->value[0] )
	{
	   send_to_char( "It's already full as it can be.\n\r", ch );
	   return;
	}
    }

    if ( dest_item == ITEM_PIPE
    &&   IS_SET( obj->value[3], PIPE_FULLOFASH ) )
    {
	send_to_char( "It's full of ashes, and needs to be emptied first.\n\r", ch );
	return;
    }

    if ( arg2[0] != '\0' )
    {
      if ( dest_item == ITEM_CONTAINER
      && (!str_cmp( arg2, "all" ) || !str_prefix( "all.", arg2 )) )
      {
	all = TRUE;
	source = NULL;
      }
      else
      /* This used to let you fill a pipe from an object on the ground.  Seems
         to me you should be holding whatever you want to fill a pipe with.
         It's nitpicking, but I needed to change it to get a mobprog to work
         right.  Check out Lord Fitzgibbon if you're curious.  -Narn */
      if ( dest_item == ITEM_PIPE )
      {
        if ( ( source = get_obj_carry( ch, arg2 ) ) == NULL )
	{
	   send_to_char( "You don't have that item.\n\r", ch );
	   return;
	}
	if ( source->item_type != src_item1 && source->item_type != src_item2
	&&   source->item_type != src_item3 &&   source->item_type != src_item4  )
	{
	   act( AT_PLAIN, "You cannot fill $p with $P!", ch, obj, source, TO_CHAR );
	   return;
	}
      }
      else
      {
	if ( ( source =  get_obj_here( ch, arg2 ) ) == NULL )
	{
	   send_to_char( "You cannot find that item.\n\r", ch );
	   return;
	}
      }
    }
    else
	source = NULL;

    if ( !source && dest_item == ITEM_PIPE )
    {
	send_to_char( "Fill it with what?\n\r", ch );
	return;
    }

    if ( !source )
    {
	bool      found = FALSE;
	OBJ_DATA *src_next;

	found = FALSE;
	separate_obj( obj );
	for ( source = ch->in_room->first_content;
	      source;
	      source = src_next )
	{
	    src_next = source->next_content;
	    if (dest_item == ITEM_CONTAINER)
	    {
		if ( !CAN_WEAR(source, ITEM_TAKE)
		||   (IS_OBJ_STAT( source, ITEM_PROTOTYPE) && !can_take_proto(ch))
		||    ch->carry_weight + get_obj_weight(source) > can_carry_w(ch)
		||   (get_obj_weight(source) + get_obj_weight(obj)/obj->count)
		    > obj->value[0] )
		  continue;
		if ( all && arg2[3] == '.'
		&&  !nifty_is_name( &arg2[4], source->name ) )
		   continue;
		obj_from_room(source);
		if ( source->item_type == ITEM_MONEY )
		{
		   ch->gold += source->value[0];
		   extract_obj( source );
		}
		else
		   obj_to_obj(source, obj);
		found = TRUE;
	    }
	    else
	    if (source->item_type == src_item1
	    ||  source->item_type == src_item2
	    ||  source->item_type == src_item3
	    ||  source->item_type == src_item4 )
	    {
		found = TRUE;
		break;
	    }
	}
	if ( !found )
	{
	    switch( src_item1 )
	    {
		default:
		  send_to_char( "There is nothing appropriate here!\n\r", ch );
		  return;
		case ITEM_FOUNTAIN:
		  send_to_char( "There is no fountain or pool here!\n\r", ch );
		  return;
		case ITEM_BLOOD:
		  send_to_char( "There is no blood pool here!\n\r", ch );
		  return;
		case ITEM_HERB_CON:
		  send_to_char( "There are no herbs here!\n\r", ch );
		  return;
		case ITEM_HERB:
		  send_to_char( "You cannot find any smoking herbs.\n\r", ch );
		  return;
	    }
	}
	if (dest_item == ITEM_CONTAINER)
	{
	  act( AT_ACTION, "You fill $p.", ch, obj, NULL, TO_CHAR );
	  act( AT_ACTION, "$n fills $p.", ch, obj, NULL, TO_ROOM );
	  return;
	}
    }

    if (dest_item == ITEM_CONTAINER)
    {
	OBJ_DATA *otmp, *otmp_next;
	char name[MAX_INPUT_LENGTH];
	CHAR_DATA *gch;
	char *pd;
	bool found = FALSE;

	if ( source == obj )
	{
	    send_to_char( "You can't fill something with itself!\n\r", ch );
	    return;
	}

	switch( source->item_type )
	{
	    default:	/* put something in container */
		if ( !source->in_room	/* disallow inventory items */
		||   !CAN_WEAR(source, ITEM_TAKE)
		||   (IS_OBJ_STAT( source, ITEM_PROTOTYPE) && !can_take_proto(ch))
		||    ch->carry_weight + get_obj_weight(source) > can_carry_w(ch)
		||   (get_obj_weight(source) + get_obj_weight(obj)/obj->count)
		    > obj->value[0] )
		{
		    send_to_char( "You can't do that.\n\r", ch );
		    return;
		}
		separate_obj( obj );
		act( AT_ACTION, "You take $P and put it inside $p.", ch, obj, source, TO_CHAR );
		act( AT_ACTION, "$n takes $P and puts it inside $p.", ch, obj, source, TO_ROOM );
		obj_from_room(source);
		obj_to_obj(source, obj);
		break;
	    case ITEM_MONEY:
		send_to_char( "You can't do that... yet.\n\r", ch );
		break;
	    case ITEM_CORPSE_PC:
		if ( IS_NPC(ch) )
		{
		    send_to_char( "You can't do that.\n\r", ch );
		    return;
		}
		
		    pd = source->short_descr;
		    pd = one_argument( pd, name );
		    pd = one_argument( pd, name );
		    pd = one_argument( pd, name );
		    pd = one_argument( pd, name );

		    if ( str_cmp( name, ch->name ) && !IS_IMMORTAL(ch) )
		    {
			bool fGroup;

			fGroup = FALSE;
			for ( gch = first_char; gch; gch = gch->next )
			{
			    if ( !IS_NPC(gch)
			    &&   is_same_group( ch, gch )
			    &&   !str_cmp( name, gch->name ) )
			    {
				fGroup = TRUE;
				break;
			    }
			}
			if ( !fGroup )
			{
			    send_to_char( "That's someone else's corpse.\n\r", ch );
			    return;
			}
		     }
		      
	    case ITEM_CONTAINER:
		if ( source->item_type == ITEM_CONTAINER  /* don't remove */
		&&   IS_SET(source->value[1], CONT_CLOSED) )
		{
		    act( AT_PLAIN, "The $d is closed.", ch, NULL, source->name, TO_CHAR );
		    return;
		}
	    case ITEM_DROID_CORPSE:
	    case ITEM_CORPSE_NPC:
		if ( (otmp=source->first_content) == NULL )
		{
		    send_to_char( "It's empty.\n\r", ch );
		    return;
		}
		separate_obj( obj );
		for ( ; otmp; otmp = otmp_next )
		{
		    otmp_next = otmp->next_content;

		    if ( !CAN_WEAR(otmp, ITEM_TAKE)
		    ||   (IS_OBJ_STAT( otmp, ITEM_PROTOTYPE) && !can_take_proto(ch))
		    ||    ch->carry_number + otmp->count > can_carry_n(ch)
		    ||    ch->carry_weight + get_obj_weight(otmp) > can_carry_w(ch)
		    ||   (get_obj_weight(source) + get_obj_weight(obj)/obj->count)
			> obj->value[0] )
			continue;
		    obj_from_obj(otmp);
		    obj_to_obj(otmp, obj);
		    found = TRUE;
		}
		if ( found )
		{
		   act( AT_ACTION, "You fill $p from $P.", ch, obj, source, TO_CHAR );
		   act( AT_ACTION, "$n fills $p from $P.", ch, obj, source, TO_ROOM );
		}
		else
		   send_to_char( "There is nothing appropriate in there.\n\r", ch );
		break;
	}
	return;
    }

    if ( source->value[1] < 1 )
    {
	send_to_char( "There's none left!\n\r", ch );
	return;
    }
    if ( source->count > 1 && source->item_type != ITEM_FOUNTAIN )
      separate_obj( source );
    separate_obj( obj );

    switch( source->item_type )
    {
	default:
	  bug( "do_fill: got bad item type: %d", source->item_type );
	  send_to_char( "Something went wrong...\n\r", ch );
	  return;
	case ITEM_FOUNTAIN:
	  if ( obj->value[1] != 0 && obj->value[2] != 0 )
	  {
	     send_to_char( "There is already another liquid in it.\n\r", ch );
	     return;
	  }
	  if ( source->item_type == ITEM_FOUNTAIN )
          {
		obj->value[2] = source->value[2];
	}
//    	  obj->value[2] = 0;
	  obj->value[1] = obj->value[0];
	  act( AT_ACTION, "You fill $p from $P.", ch, obj, source, TO_CHAR );
	  act( AT_ACTION, "$n fills $p from $P.", ch, obj, source, TO_ROOM );
	  return;
	case ITEM_BLOOD:
	  if ( obj->value[1] != 0 && obj->value[2] != 13 )
	  {
	     send_to_char( "There is already another liquid in it.\n\r", ch );
	     return;
	  }
	  obj->value[2] = 13;
	  if ( source->value[1] < diff )
	    diff = source->value[1];
	  obj->value[1] += diff;
	  act( AT_ACTION, "You fill $p from $P.", ch, obj, source, TO_CHAR );
	  act( AT_ACTION, "$n fills $p from $P.", ch, obj, source, TO_ROOM );
	  if ( (source->value[1] -= diff) < 1 )
	  {
 	     extract_obj( source );
	     make_bloodstain( ch );
	  }
	  return;
	case ITEM_HERB:
	  if ( obj->value[1] != 0 && obj->value[2] != source->value[2] )
	  {
	     send_to_char( "There is already another type of herb in it.\n\r", ch );
	     return;
	  }
	  obj->value[2] = source->value[2];
	  if ( source->value[1] < diff )
	    diff = source->value[1];
	  obj->value[1] += diff;
	  act( AT_ACTION, "You fill $p with $P.", ch, obj, source, TO_CHAR );
	  act( AT_ACTION, "$n fills $p with $P.", ch, obj, source, TO_ROOM );
	  if ( (source->value[1] -= diff) < 1 )
 	     extract_obj( source );
	  return;
	case ITEM_HERB_CON:
	  if ( obj->value[1] != 0 && obj->value[2] != source->value[2] )
	  {
	     send_to_char( "There is already another type of herb in it.\n\r", ch );
	     return;
	  }
	  obj->value[2] = source->value[2];
	  if ( source->value[1] < diff )
	    diff = source->value[1];
	  obj->value[1] += diff;
	  source->value[1] -= diff;
	  act( AT_ACTION, "You fill $p from $P.", ch, obj, source, TO_CHAR );
	  act( AT_ACTION, "$n fills $p from $P.", ch, obj, source, TO_ROOM );
	  return;
	case ITEM_DRINK_CON:
	  if ( obj->value[1] != 0 && obj->value[2] != source->value[2] )
	  {
	     send_to_char( "There is already another liquid in it.\n\r", ch );
	     return;
	  }
	  obj->value[2] = source->value[2];
	  if ( source->value[1] < diff )
	    diff = source->value[1];
	  obj->value[1] += diff;
	  source->value[1] -= diff;
	  act( AT_ACTION, "You fill $p from $P.", ch, obj, source, TO_CHAR );
	  act( AT_ACTION, "$n fills $p from $P.", ch, obj, source, TO_ROOM );
	  return;
    }
}

void do_drink( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    OBJ_DATA *obj;
    int amount;
    int liquid;

    argument = one_argument( argument, arg );
    /* munch optional words */
    if ( !str_cmp( arg, "from" ) && argument[0] != '\0' )
	argument = one_argument( argument, arg );
    if( IS_DROID( ch ) )
    {
       ch_printf( ch, "Your mechanical body would find fluids useless.\n\r" );
       return;
    }

    if ( arg[0] == '\0' )
    {
	for ( obj = ch->in_room->first_content; obj; obj = obj->next_content )
	    if ( (obj->item_type == ITEM_FOUNTAIN)
	    ||   (obj->item_type == ITEM_BLOOD) )
		break;

	if ( !obj )
	{
	    send_to_char( "Drink what?\n\r", ch );
	    return;
	}
    }
    else
    {
	if ( ( obj = get_obj_here( ch, arg ) ) == NULL )
	{
	    send_to_char( "You can't find it.\n\r", ch );
	    return;
	}
    }

    if ( obj->count > 1 && obj->item_type != ITEM_FOUNTAIN )
	separate_obj(obj);

    if ( !IS_NPC(ch) && ch->pcdata->condition[COND_DRUNK] > 40 )
    {
	send_to_char( "You fail to reach your mouth.  *Hic*\n\r", ch );
	return;
    }

    switch ( obj->item_type )
    {
    default:
	if ( obj->carried_by == ch )
	{
	    act( AT_ACTION, "$n lifts $p up to $s mouth and tries to drink from it...", ch, obj, NULL, TO_ROOM );
	    act( AT_ACTION, "You bring $p up to your mouth and try to drink from it...", ch, obj, NULL, TO_CHAR );
	}
	else
	{
	    act( AT_ACTION, "$n gets down and tries to drink from $p... (Is $e feeling ok?)", ch, obj, NULL, TO_ROOM );
	    act( AT_ACTION, "You get down on the ground and try to drink from $p...", ch, obj, NULL, TO_CHAR );
	}
	break;
    case ITEM_ELIXIR:
        if( obj->carried_by == ch )
           do_quaff( ch, obj->name );
        else
           send_to_char("You're not carrying that.\n\r", ch);
        break;
    case ITEM_POTION:
	if ( obj->carried_by == ch )
	   do_quaff( ch, obj->name );
	else
	   send_to_char( "You're not carrying that.\n\r", ch );
	break;

    case ITEM_FOUNTAIN:
	if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
	{
	   act( AT_ACTION, "$n drinks from the fountain.", ch, NULL, NULL, TO_ROOM );
	   send_to_char( "You take a long thirst quenching drink.\n\r", ch );
	}

	if ( !IS_NPC(ch) )
	    ch->pcdata->condition[COND_THIRST] = 40;
	break;

    case ITEM_DRINK_CON:
	if ( obj->value[1] <= 0 )
	{
	    send_to_char( "It is already empty.\n\r", ch );
	    return;
	}

	if ( ( liquid = obj->value[2] ) >= LIQ_MAX )
	{
	    bug( "Do_drink: bad liquid number %d.", liquid );
	    liquid = obj->value[2] = 0;
	}

	if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
	{
	   act( AT_ACTION, "$n drinks $T from $p.",
		ch, obj, liq_table[liquid].liq_name, TO_ROOM );
	   act( AT_ACTION, "You drink $T from $p.",
		ch, obj, liq_table[liquid].liq_name, TO_CHAR );
	}

	amount = 1; /* UMIN(amount, obj->value[1]); */
	/* what was this? concentrated drinks?  concentrated water
	   too I suppose... sheesh! */
        if( !IS_NPC(ch) )
        {
   	   gain_condition( ch, COND_DRUNK,
	       amount * liq_table[liquid].liq_affect[COND_DRUNK  ] );
	   gain_condition( ch, COND_FULL,
	       amount * liq_table[liquid].liq_affect[COND_FULL   ] );
	   gain_condition( ch, COND_THIRST,
	       amount * liq_table[liquid].liq_affect[COND_THIRST ] );
        }
//choke & puke on saltwater :P  Raijen, 9-21-01	

	if ( obj->value[2] == 14 )
	{
	   act( AT_ACTION, "$n gags and chokes on the saltwater, and proceeds to empty the contents of their stomach in the corner",
		ch, obj, liq_table[liquid].liq_name, TO_ROOM );
	   act( AT_ACTION, "You choke and gag onthe saltwater!.  You puke all over the corner!",
		ch, obj, liq_table[liquid].liq_name, TO_CHAR );
	}

	if ( !IS_NPC(ch) )
	{
	    if ( ch->pcdata->condition[COND_DRUNK]  > 24 )
		send_to_char( "You feel quite sloshed.\n\r", ch );
	    else
	    if ( ch->pcdata->condition[COND_DRUNK]  > 18 )
		send_to_char( "You feel very drunk.\n\r", ch );
	    else
	    if ( ch->pcdata->condition[COND_DRUNK]  > 12 )
		send_to_char( "You feel drunk.\n\r", ch );
	    else
	    if ( ch->pcdata->condition[COND_DRUNK]  > 8 )
		send_to_char( "You feel a little drunk.\n\r", ch );
	    else
	    if ( ch->pcdata->condition[COND_DRUNK]  > 5 )
		send_to_char( "You feel light headed.\n\r", ch );

	    if ( ch->pcdata->condition[COND_FULL]   > 40 )
		send_to_char( "You are full.\n\r", ch );

	    if ( ch->pcdata->condition[COND_THIRST] > 40 )
		send_to_char( "You feel bloated.\n\r", ch );
	    else
	    if ( ch->pcdata->condition[COND_THIRST] > 36 )
		send_to_char( "Your stomach is sloshing around.\n\r", ch );
	    else
	    if ( ch->pcdata->condition[COND_THIRST] > 30 )
		send_to_char( "You do not feel thirsty.\n\r", ch );
	}

	if ( obj->value[3] )
	{
	    /* The drink was poisoned! */
	    AFFECT_DATA af;

	    act( AT_POISON, "$n sputters and gags.", ch, NULL, NULL, TO_ROOM );
	    act( AT_POISON, "You sputter and gag.", ch, NULL, NULL, TO_CHAR );
	    ch->mental_state = URANGE( 20, ch->mental_state + 5, 100 );
	    af.type      = gsn_poison;
	    af.duration  = 3 * obj->value[3];
	    af.location  = APPLY_NONE;
	    af.modifier  = 0;
	    af.bitvector = AFF_POISON;
	    affect_join( ch, &af );
	}

	obj->value[1] -= amount;
	break;
    }
    WAIT_STATE(ch, PULSE_PER_SECOND );
    return;
}


#endif


void do_eat( CHAR_DATA *ch, char *argument )
{
    OBJ_DATA *obj;
    ch_ret retcode;
    int foodcond;


    if ( argument[0] == '\0' )
    {
	send_to_char( "Eat what?\n\r", ch );
	return;
    }
    if( IS_DROID( ch ) )
    {
        send_to_char("Aren't you a little too mechanical for that?", ch );
        return;
    }

    if ( IS_NPC(ch) || ch->pcdata->condition[COND_FULL] > 5 )
	if ( ms_find_obj(ch) )
	    return;

    if ( (obj = find_obj(ch, argument, TRUE)) == NULL )
	return;

    if ( !IS_IMMORTAL(ch) )
    {
	if ( obj->item_type != ITEM_FOOD && obj->item_type != ITEM_PILL )
	{
	    act( AT_ACTION, "$n starts to nibble on $p... ($e must really be hungry)",  ch, obj, NULL, TO_ROOM );
	    act( AT_ACTION, "You try to nibble on $p...", ch, obj, NULL, TO_CHAR );
	    return;
	}

	if ( !IS_NPC(ch) && ch->pcdata->condition[COND_FULL] > COND_BONUS_THREE && obj->item_type != ITEM_PILL )
	{
	    send_to_char( "You are too full to eat more.\n\r", ch );
	    return;
	}
    }

    /* required due to object grouping */
    separate_obj( obj );
    
    WAIT_STATE( ch, PULSE_PER_SECOND/2 );
    
    if ( obj->in_obj )
    {
	act( AT_PLAIN, "You take $p from $P.", ch, obj, obj->in_obj, TO_CHAR );
	act( AT_PLAIN, "$n takes $p from $P.", ch, obj, obj->in_obj, TO_ROOM );
    }
    if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
    {
      if ( !obj->action_desc || obj->action_desc[0]=='\0' )
      {
        act( AT_ACTION, "$n eats $p.",  ch, obj, NULL, TO_ROOM );
        act( AT_ACTION, "You eat $p.", ch, obj, NULL, TO_CHAR );
      }
      else
        actiondesc( ch, obj, NULL ); 
    }

    switch ( obj->item_type )
    {

    case ITEM_FOOD:
	if ( obj->timer > 0 && obj->value[1] > 0 )
	   foodcond = (obj->timer/12) / obj->value[1];
	else
	   foodcond = 10;
        foodcond = UMIN( foodcond, 10 );

	if ( !IS_NPC(ch) )
	{
	    int condition;

	    condition = ch->pcdata->condition[COND_FULL];
	    gain_condition( ch, COND_FULL, (obj->value[0] * foodcond) / 10 );
	    if ( condition <= 1 && ch->pcdata->condition[COND_FULL] > 1 )
		send_to_char( "You are no longer hungry.\n\r", ch );
            else if(  ch->pcdata->condition[COND_FULL] > COND_BONUS_THREE )
                send_to_char( "You feel like you might explode.\n\r", ch );
            else if( ch->pcdata->condition[COND_FULL] > COND_BONUS_TWO )
                send_to_char( "Your belt starts to feel tight.\n\r", ch );
            else if( ch->pcdata->condition[COND_FULL] > COND_BONUS_ONE )
                send_to_char( "You are stuffed.\n\r", ch );
	    else if ( ch->pcdata->condition[COND_FULL] > 40 )
		send_to_char( "You are full.\n\r", ch );
	}

	if (  obj->value[3] != 0
	||   (foodcond < 4 && number_range( 0, foodcond + 1 ) == 0) )
	{
	    /* The food was poisoned! */
	    AFFECT_DATA af;

	    if ( obj->value[3] != 0 )
	    {
		act( AT_POISON, "$n chokes and gags.", ch, NULL, NULL, TO_ROOM );
		act( AT_POISON, "You choke and gag.", ch, NULL, NULL, TO_CHAR );
		ch->mental_state = URANGE( 20, ch->mental_state + 5, 100 );
	    }
	    else
	    {
		act( AT_POISON, "$n gags on $p.", ch, obj, NULL, TO_ROOM );
		act( AT_POISON, "You gag on $p.", ch, obj, NULL, TO_CHAR );
		ch->mental_state = URANGE( 15, ch->mental_state + 5, 100 );
	    }

	    af.type      = gsn_poison;
	    af.duration  = 2 * obj->value[0]
	    		 * (obj->value[3] > 0 ? obj->value[3] : 1);
	    af.location  = APPLY_NONE;
	    af.modifier  = 0;
	    af.bitvector = AFF_POISON;
	    affect_join( ch, &af );
	}
	break;

    case ITEM_PILL:
	/* allow pills to fill you, if so desired */
	if ( !IS_NPC(ch) && obj->value[4] )
	{
	    int condition;

	    condition = ch->pcdata->condition[COND_FULL];
	    gain_condition( ch, COND_FULL, obj->value[4] );
            if ( condition <= 1 && ch->pcdata->condition[COND_FULL] > 1 )
                send_to_char( "You are no longer hungry.\n\r", ch );
            else if(  ch->pcdata->condition[COND_FULL] > COND_BONUS_THREE )
                send_to_char( "You feel like you might explode.\n\r", ch );
            else if( ch->pcdata->condition[COND_FULL] > COND_BONUS_TWO )
                send_to_char( "Your belt starts to feel tight.\n\r", ch );
            else if( ch->pcdata->condition[COND_FULL] > COND_BONUS_ONE )
                send_to_char( "You are stuffed.\n\r", ch );
            else if ( ch->pcdata->condition[COND_FULL] > 40 )
                send_to_char( "You are full.\n\r", ch );
	}
        retcode = rNONE;
        if( IS_VALID_SN( obj->value[1] ) )
    	   retcode = obj_cast_spell( obj->value[1], obj->value[0], ch, ch, NULL );
	if ( retcode == rNONE && IS_VALID_SN( obj->value[2] ) )
	  retcode = obj_cast_spell( obj->value[2], obj->value[0], ch, ch, NULL );
	if ( retcode == rNONE && IS_VALID_SN( obj->value[3] ) )
	  retcode = obj_cast_spell( obj->value[3], obj->value[0], ch, ch, NULL );
	break;
    }

    if ( obj->serial == cur_obj )
      global_objcode = rOBJ_EATEN;
    extract_obj( obj );
    return;
}

void do_quaff( CHAR_DATA *ch, char *argument )
{
    OBJ_DATA *obj;
    ch_ret retcode = rNONE;

    if( IS_DROID(ch ) )
    {
       ch_printf( ch, "Your mechanical body would find fluids useless.\n\r" );
       return;
    }
    if ( argument[0] == '\0' || !str_cmp(argument, "") )
    {
	send_to_char( "Quaff what?\n\r", ch );
	return;
    }

    if ( (obj = find_obj(ch, argument, TRUE)) == NULL )
	return;

    if ( obj->item_type != ITEM_POTION && obj->item_type != ITEM_ELIXIR)
    {
	if ( obj->item_type == ITEM_DRINK_CON )
	   do_drink( ch, obj->name );
	else
	{
	   act( AT_ACTION, "$n lifts $p up to $s mouth and tries to drink from it...", ch, obj, NULL, TO_ROOM );
	   act( AT_ACTION, "You bring $p up to your mouth and try to drink from it...", ch, obj, NULL, TO_CHAR );
	}
	return;
    }

    separate_obj( obj );
    if ( obj->in_obj )
    {
	act( AT_PLAIN, "You take $p from $P.", ch, obj, obj->in_obj, TO_CHAR );
	act( AT_PLAIN, "$n takes $p from $P.", ch, obj, obj->in_obj, TO_ROOM );
    }

    /*
     * If fighting, chance of dropping potion			-Thoric
     */
    if ( ch->fighting && number_percent( ) > (get_curr_dex(ch) * 2 + 48) )
    {
	act( AT_MAGIC, "$n accidentally drops $p and it smashes into a thousand fragments.", ch, obj, NULL, TO_ROOM );
	act( AT_MAGIC, "Oops... $p gets knocked from your hands and smashes into pieces!", ch, obj, NULL ,TO_CHAR );
    }
    else
    {
	if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
	{
	    act( AT_ACTION, "$n quaffs $p.",  ch, obj, NULL, TO_ROOM );
	    act( AT_ACTION, "You quaff $p.", ch, obj, NULL, TO_CHAR );
	}

        WAIT_STATE( ch, PULSE_PER_SECOND/4 );
        
	gain_condition( ch, COND_THIRST, 1 );
        if(obj->item_type == ITEM_POTION )
        {
           if( IS_VALID_SN( obj->value[1] ) )
               retcode = obj_cast_spell( obj->value[1], obj->value[0], ch, ch, NULL );
	   if ( retcode == rNONE && IS_VALID_SN( obj->value[2] ) )
	       retcode = obj_cast_spell( obj->value[2], obj->value[0], ch, ch, NULL );
	   if ( retcode == rNONE && IS_VALID_SN( obj->value[3] ) )
	       retcode = obj_cast_spell( obj->value[3], obj->value[0], ch, ch, NULL );
        }
        else if(obj->item_type == ITEM_ELIXIR )
        {
            retcode = rNONE;
            /* The old method 
            switch(obj->value[0])
            {
            default: break;
            case MEDICINE_HP: ch->hit += obj->value[1]; 
               ch_printf(ch, "That feels much better, you feel healed %d points of health.\n\r", obj->value[1]); 
               if(ch->hit > ch->max_hit)
                  ch->hit = ch->max_hit;
               break;
            case MEDICINE_MV: ch->move += obj->value[1];
               ch_printf(ch, "That feels much better, you feel rejuvenated %d points of movement.\n\r", obj->value[1]);
               if(ch->move > ch->max_move)
                  ch->move = ch->max_move;
               break;
            case MEDICINE_POISON: retcode = obj_cast_spell(skill_lookup("cure poison"), obj->value[1], ch, ch, NULL); break;
            case MEDICINE_BLINDNESS: retcode = obj_cast_spell(skill_lookup("cure blindness"), obj->value[1], ch, ch, NULL); break;
            case MEDICINE_CBLIND: retcode = obj_cast_spell( skill_lookup("blindness"), obj->value[1], ch, ch, NULL); break;
            case MEDICINE_CPOISON: retcode = obj_cast_spell( skill_lookup("poison"), obj->value[1], ch, ch, NULL); break;
            case MEDICINE_SLEEP: retcode = obj_cast_spell( skill_lookup("sleep"), obj->value[1], ch, ch, NULL); break;
            }
           if(retcode == rNONE)
           {
            switch(obj->value[2])
            {
            default: break;
            case MEDICINE_HP: ch->hit += obj->value[3]; 
               ch_printf(ch, "That feels much better, you feel healed %d points of health.\n\r", obj->value[3]);
               if(ch->hit > ch->max_hit)
                  ch->hit = ch->max_hit;
               break;
            case MEDICINE_MV: ch->move += obj->value[3];
               ch_printf(ch, "That feels much better, you feel rejuvenated %d points of movement.\n\r", obj->value[3]);
               if(ch->move > ch->max_move)
                  ch->move = ch->max_move;
               break;
            case MEDICINE_POISON: retcode = obj_cast_spell(skill_lookup("cure poison"), obj->value[3], ch, ch, NULL); break;
            case MEDICINE_BLINDNESS: retcode = obj_cast_spell(skill_lookup("cure blindness"), obj->value[3], ch, ch, NULL);break;
            case MEDICINE_CBLIND: retcode = obj_cast_spell( skill_lookup("blindness"), obj->value[3], ch, ch, NULL); break;
            case MEDICINE_CPOISON: retcode = obj_cast_spell( skill_lookup("poison"), obj->value[3], ch, ch, NULL); break;
            case MEDICINE_SLEEP: retcode = obj_cast_spell( skill_lookup("sleep"), obj->value[3], ch, ch, NULL); break; 
            }
           }
*/
           /* The new and easier method
            * -Lajos
            */
          if( obj->value[0] > 0 && IS_VALID_MEDICINE( obj->value[0] ) )
             retcode = obj_cast_spell( obj->value[0] + TYPE_MEDICINE, obj->value[1], ch, ch, NULL );
          if( retcode != rVICT_DIED && obj->value[2] > 0 && IS_VALID_MEDICINE( obj->value[2] ) )
             retcode = obj_cast_spell( obj->value[2] + TYPE_MEDICINE, obj->value[3], ch, ch, NULL );
        }
    }
    if ( cur_obj == obj->serial )
      global_objcode = rOBJ_QUAFFED;
    extract_obj( obj );
    return;
}

void do_rdesc( CHAR_DATA *ch, char *argument ) //Charles Made This. (7/14/02)
{
   ROOM_INDEX_DATA *room;
   HOME_DATA *home;

   room = ch->in_room;
   if ( IS_SET(ch->in_room->room_flags, ROOM_EMPTY_HOME) )
   {
     send_to_char( "&r&RThat's Not Your Home!&w\n\r", ch );
     return;
   }
/*
   if ( ch->plr_home == NULL )
   {
     send_to_char( "&r&RYou don't own a home!&w\n\r", ch );
     return;
   }
 */
   home = get_home_by_vnum( ch->in_room->vnum );
   if( home == NULL )
   {
      send_to_char("This isn't a player home.\n\r", ch );
      return;
   }
   if( !str_cmp( home->player, ch->name ) )
   {
     do_redit( ch, "desc" );
     fold_area( room->area, room->area->filename, FALSE );
   }
   else
   {
     send_to_char( "&r&RThat's Not Your Home!&w\n\r", ch );
     return;
   }
}

void do_recite( CHAR_DATA *ch, char *argument )
{
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    OBJ_DATA *scroll;
    OBJ_DATA *obj;
    ch_ret    retcode;

    argument = one_argument( argument, arg1 );
    argument = one_argument( argument, arg2 );

    if ( arg1[0] == '\0' )
    {
	send_to_char( "Activate what?\n\r", ch );
	return;
    }

    if ( ms_find_obj(ch) )
	return;

    if ( ( scroll = get_obj_carry( ch, arg1 ) ) == NULL )
    {
	send_to_char( "You do not have that item.\n\r", ch );
	return;
    }

    if ( scroll->item_type != ITEM_SCROLL )
    {
	act( AT_ACTION, "$n attempts to activate $p ... the silly fool.",  ch, scroll, NULL, TO_ROOM );
	act( AT_ACTION, "You try to activate $p. (Now what?)", ch, scroll, NULL, TO_CHAR );
	return;
    }

    if ( IS_NPC(ch) 
    && (scroll->pIndexData->vnum == OBJ_VNUM_SCROLL_SCRIBING) )
    {
	send_to_char( "As a mob, this dialect is foreign to you.\n\r", ch );
	return;
    }

    if( ( scroll->pIndexData->vnum == OBJ_VNUM_SCROLL_SCRIBING)
      &&(ch->top_level + 10 < scroll->value[0]))
    {
        send_to_char( "This item is too complex for you to understand.\n\r", ch);
        return;
    }

    obj = NULL;
    if ( arg2[0] == '\0' )
	victim = ch;
    else
    {
	if ( ( victim = get_char_room ( ch, arg2 ) ) == NULL
	&&   ( obj    = get_obj_here  ( ch, arg2 ) ) == NULL )
	{
	    send_to_char( "You can't find it.\n\r", ch );
	    return;
	}
    }

    separate_obj( scroll );
    act( AT_MAGIC, "$n activate $p.", ch, scroll, NULL, TO_ROOM );
    act( AT_MAGIC, "You activate $p.", ch, scroll, NULL, TO_CHAR );

    
    WAIT_STATE( ch, PULSE_PER_SECOND/2 );

    retcode = obj_cast_spell( scroll->value[1], scroll->value[0], ch, victim, obj );
    if ( retcode == rNONE )
      retcode = obj_cast_spell( scroll->value[2], scroll->value[0], ch, victim, obj );
    if ( retcode == rNONE )
      retcode = obj_cast_spell( scroll->value[3], scroll->value[0], ch, victim, obj );

    if ( scroll->serial == cur_obj )
      global_objcode = rOBJ_USED;
    extract_obj( scroll );
    return;
}


/*
 * Function to handle the state changing of a triggerobject (lever)  -Thoric
 */
void pullorpush( CHAR_DATA *ch, OBJ_DATA *obj, bool pull )
{
    char buf[MAX_STRING_LENGTH];
    CHAR_DATA		*rch;
    bool		 isup;
    ROOM_INDEX_DATA	*room,  *to_room;
    EXIT_DATA		*pexit, *pexit_rev;
    int			 edir;
    char		*txt;

    if ( IS_SET( obj->value[0], TRIG_UP ) )
      isup = TRUE;
    else
      isup = FALSE;
    switch( obj->item_type )
    {
	default:
	  sprintf( buf, "You can't %s that!\n\r", pull ? "pull" : "push" );
	  send_to_char( buf, ch );
	  return;
	  break;
	case ITEM_SWITCH:
	case ITEM_LEVER:
	case ITEM_PULLCHAIN:
	  if ( (!pull && isup) || (pull && !isup) )
	  {
		sprintf( buf, "It is already %s.\n\r", isup ? "up" : "down" );
		send_to_char( buf, ch );
		return;
 	  }
	case ITEM_BUTTON:
	  if ( (!pull && isup) || (pull & !isup) )
	  {
		sprintf( buf, "It is already %s.\n\r", isup ? "in" : "out" );
		send_to_char( buf, ch );
		return;
	  }
	  break;
    }
    sprintf( buf, "$n %s $p.", pull ? "pulls" : "pushes" );
    act( AT_ACTION, buf,  ch, obj, NULL, TO_ROOM );
    sprintf( buf, "You %s $p.", pull ? "pull" : "push" );
    act( AT_ACTION, buf, ch, obj, NULL, TO_CHAR );

    if( pull )
    {
	if ( !IS_SET(obj->value[0], TRIG_AUTORETURN ) )
 	  REMOVE_BIT( obj->value[0], TRIG_UP );
 	oprog_pull_trigger( ch, obj );
    }
    if( !pull )
    {
	if ( !IS_SET(obj->value[0], TRIG_AUTORETURN ) )
	  SET_BIT( obj->value[0], TRIG_UP );
	oprog_push_trigger( ch, obj );
    }
    oprog_use_trigger( ch, obj, NULL, NULL, NULL );
    /* Anything past here doesn't seem to work anyway 
     * -Lajos
    return;
     */
    if ( IS_SET( obj->value[0], TRIG_TELEPORT )
    ||   IS_SET( obj->value[0], TRIG_TELEPORTALL )
    ||   IS_SET( obj->value[0], TRIG_TELEPORTPLUS ) )
    {
	int flags;

	if ( ( room = get_room_index( obj->value[1] ) ) == NULL )
	{
	    bug( "PullOrPush: obj points to invalid room %d", obj->value[1] );
	    return;
	}
	flags = 0;
	if ( IS_SET( obj->value[0], TRIG_SHOWROOMDESC ) )
	  SET_BIT( flags, TELE_SHOWDESC );
	if ( IS_SET( obj->value[0], TRIG_TELEPORTALL ) )
	  SET_BIT( flags, TELE_TRANSALL );
	if ( IS_SET( obj->value[0], TRIG_TELEPORTPLUS ) )
	  SET_BIT( flags, TELE_TRANSALLPLUS );

	teleport( ch, obj->value[1], flags );
	return;
    }

    if ( IS_SET( obj->value[0], TRIG_RAND4 )
    ||	 IS_SET( obj->value[0], TRIG_RAND6 ) )
    {
	int maxd;

	if ( ( room = get_room_index( obj->value[1] ) ) == NULL )
	{
	    bug( "PullOrPush: obj points to invalid room %d", obj->value[1] );
	    return;
	}

	if ( IS_SET( obj->value[0], TRIG_RAND4 ) )
	  maxd = 3;
	else
	  maxd = 5;

	randomize_exits( room, maxd );
	for ( rch = room->first_person; rch; rch = rch->next_in_room )
	{
	   send_to_char( "You hear a loud rumbling sound.\n\r", rch );
	   send_to_char( "Something seems different...\n\r", rch );
	}
    }
    if ( IS_SET( obj->value[0], TRIG_DOOR ) )
    {
	room = get_room_index( obj->value[1] );
	if ( !room )
	  room = obj->in_room;
	if ( !room )
	{
	  bug( "PullOrPush: obj points to invalid room %d", obj->value[1] );
	  return;
	}	
	if ( IS_SET( obj->value[0], TRIG_D_NORTH ) )
	{
	  edir = DIR_NORTH;
	  txt = "to the north";
	}
	else
	if ( IS_SET( obj->value[0], TRIG_D_SOUTH ) )
	{
	  edir = DIR_SOUTH;
	  txt = "to the south";
	}
	else
	if ( IS_SET( obj->value[0], TRIG_D_EAST ) )
	{
	  edir = DIR_EAST;
	  txt = "to the east";
	}
	else
	if ( IS_SET( obj->value[0], TRIG_D_WEST ) )
	{
	  edir = DIR_WEST;
	  txt = "to the west";
	}
	else
	if ( IS_SET( obj->value[0], TRIG_D_UP ) )
	{
	  edir = DIR_UP;
	  txt = "from above";
	}
	else
	if ( IS_SET( obj->value[0], TRIG_D_DOWN ) )
	{
	  edir = DIR_DOWN;
	  txt = "from below";
	}
	else
	{
	  bug( "PullOrPush: door: no direction flag set.", 0 );
	  return;
	}
	pexit = get_exit( room, edir );
	if ( !pexit )
	{
	    if ( !IS_SET( obj->value[0], TRIG_PASSAGE ) )
	    {
		bug( "PullOrPush: obj points to non-exit %d", obj->value[1] );
		return;
	    }
	    to_room = get_room_index( obj->value[2] );
	    if ( !to_room )
	    {
		bug( "PullOrPush: dest points to invalid room %d", obj->value[2] );
		return;
	    }
	    pexit = make_exit( room, to_room, edir );
	    pexit->keyword	= STRALLOC( "" );
	    pexit->description	= STRALLOC( "" );
	    pexit->key		= -1;
	    pexit->exit_info	= 0;
	    top_exit++;
	    act( AT_PLAIN, "A passage opens!", ch, NULL, NULL, TO_CHAR );
	    act( AT_PLAIN, "A passage opens!", ch, NULL, NULL, TO_ROOM );
	    return;
	}
	if ( IS_SET( obj->value[0], TRIG_UNLOCK )
	&&   IS_SET( pexit->exit_info, EX_LOCKED) )
	{
	    REMOVE_BIT(pexit->exit_info, EX_LOCKED);
	    act( AT_PLAIN, "You hear a faint click $T.", ch, NULL, txt, TO_CHAR );
	    act( AT_PLAIN, "You hear a faint click $T.", ch, NULL, txt, TO_ROOM );
	    if ( ( pexit_rev = pexit->rexit ) != NULL
	    &&   pexit_rev->to_room == ch->in_room )
		REMOVE_BIT( pexit_rev->exit_info, EX_LOCKED );
	    return;
	}
	if ( IS_SET( obj->value[0], TRIG_LOCK   )
	&&  !IS_SET( pexit->exit_info, EX_LOCKED) )
	{
	    SET_BIT(pexit->exit_info, EX_LOCKED);
	    act( AT_PLAIN, "You hear a faint click $T.", ch, NULL, txt, TO_CHAR );
	    act( AT_PLAIN, "You hear a faint click $T.", ch, NULL, txt, TO_ROOM );
	    if ( ( pexit_rev = pexit->rexit ) != NULL
	    &&   pexit_rev->to_room == ch->in_room )
		SET_BIT( pexit_rev->exit_info, EX_LOCKED );
	    return;
	}
	if ( IS_SET( obj->value[0], TRIG_OPEN   )
	&&   IS_SET( pexit->exit_info, EX_CLOSED) )
	{
	    REMOVE_BIT(pexit->exit_info, EX_CLOSED);
	    for ( rch = room->first_person; rch; rch = rch->next_in_room )
		act( AT_ACTION, "The $d opens.", rch, NULL, pexit->keyword, TO_CHAR );
	    if ( ( pexit_rev = pexit->rexit ) != NULL
	    &&   pexit_rev->to_room == ch->in_room )
	    {
		REMOVE_BIT( pexit_rev->exit_info, EX_CLOSED );
		for ( rch = to_room->first_person; rch; rch = rch->next_in_room )
		    act( AT_ACTION, "The $d opens.", rch, NULL, pexit_rev->keyword, TO_CHAR );
	    }
	    check_room_for_traps( ch, trap_door[edir]);
	    return;
	}
	if ( IS_SET( obj->value[0], TRIG_CLOSE   )
	&&  !IS_SET( pexit->exit_info, EX_CLOSED) )
	{
	    SET_BIT(pexit->exit_info, EX_CLOSED);
	    for ( rch = room->first_person; rch; rch = rch->next_in_room )
		act( AT_ACTION, "The $d closes.", rch, NULL, pexit->keyword, TO_CHAR );
	    if ( ( pexit_rev = pexit->rexit ) != NULL
	    &&   pexit_rev->to_room == ch->in_room )
	    {
		SET_BIT( pexit_rev->exit_info, EX_CLOSED );
		for ( rch = to_room->first_person; rch; rch = rch->next_in_room )
		    act( AT_ACTION, "The $d closes.", rch, NULL, pexit_rev->keyword, TO_CHAR );
	    }
	    check_room_for_traps( ch, trap_door[edir]);
	    return;
	}
    }
}


void do_pull( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    OBJ_DATA *obj;

    one_argument( argument, arg );
    if ( arg[0] == '\0' )
    {
	send_to_char( "Pull what?\n\r", ch );
	return;
    }

    if ( ms_find_obj(ch) )
	return;

    if ( ( obj = get_obj_here( ch, arg ) ) == NULL )
    {
	act( AT_PLAIN, "I see no $T here.", ch, NULL, arg, TO_CHAR );
	return;
    }

    pullorpush( ch, obj, TRUE );
}

void do_push( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    OBJ_DATA *obj;

    one_argument( argument, arg );
    if ( arg[0] == '\0' )
    {
	send_to_char( "Push what?\n\r", ch );
	return;
    }

    if ( ms_find_obj(ch) )
	return;

    if ( ( obj = get_obj_here( ch, arg ) ) == NULL )
    {
	act( AT_PLAIN, "I see no $T here.", ch, NULL, arg, TO_CHAR );
	return;
    }

    pullorpush( ch, obj, FALSE );
}

/* pipe commands (light, tamp, smoke) by Thoric */
void do_tamp( CHAR_DATA *ch, char *argument )
{
    OBJ_DATA *pipe;
    char arg[MAX_INPUT_LENGTH];

    one_argument( argument, arg );
    if ( arg[0] == '\0' )
    {
	send_to_char( "Tamp what?\n\r", ch );
	return;
    }

    if ( ms_find_obj(ch) )
	return;

    if ( (pipe = get_obj_here( ch, arg )) == NULL )
    {
	send_to_char( "You can't find that.\n\r", ch );
	return;
    }
    if ( pipe->item_type != ITEM_PIPE && pipe->item_type != ITEM_CIGAR )
    {
	send_to_char( "You can't tamp that.\n\r", ch );
	return;
    }
    if ( !IS_SET( pipe->value[3], PIPE_TAMPED ) )
    {
	act( AT_ACTION, "You gently tamp $p.", ch, pipe, NULL, TO_CHAR );
	act( AT_ACTION, "$n gently tamps $p.", ch, pipe, NULL, TO_ROOM );
	SET_BIT( pipe->value[3], PIPE_TAMPED );
	return;
    }
    send_to_char( "It doesn't need tamping.\n\r", ch );
}

void do_smoke( CHAR_DATA *ch, char *argument )
{
    OBJ_DATA *pipe;
    char arg[MAX_INPUT_LENGTH];

    one_argument( argument, arg );
    if ( arg[0] == '\0' )
    {
	send_to_char( "Smoke what?\n\r", ch );
	return;
    }
    if( IS_DROID(ch) )
    {
        send_to_char("You're a droid, and that resin's hard to get out.\n\r", ch);
        return;
    }
    if ( ms_find_obj(ch) )
	return;

    if ( (pipe = get_obj_here( ch, arg )) == NULL )
    {
	send_to_char( "You can't find that.\n\r", ch );
	return;
    }
    separate_obj( pipe );
    if ( pipe->item_type != ITEM_PIPE && pipe->item_type != ITEM_CIGAR)
    {
	act( AT_ACTION, "You try to smoke $p and get a tasty mouthful of raunchy spit, and tar.", ch, pipe, NULL, TO_CHAR );
	act( AT_ACTION, "$n tries to smoke $p... ($e must seriously be fiending, what's in $s pipe?)", ch, pipe, NULL, TO_ROOM );
	return;
    }
    if ( !IS_SET( pipe->value[3], PIPE_LIT ) )
    {
	act( AT_ACTION, "You try to smoke $p, but it's not lit.", ch, pipe, NULL, TO_CHAR );
	act( AT_ACTION, "$n tries to smoke $p, but it's not lit.", ch, pipe, NULL, TO_ROOM );
	return;
    }
    if ( pipe->value[1] > 0 )
    {
	if ( !oprog_use_trigger( ch, pipe, NULL, NULL, NULL ) )
	{
	   act( AT_ACTION, "You draw thoughtfully from $p.", ch, pipe, NULL, TO_CHAR );
	   act( AT_ACTION, "$n draws thoughtfully from $p.", ch, pipe, NULL, TO_ROOM );
	}
        ch->smoke_timer = 3;

	if ( IS_VALID_HERB( pipe->value[2] ) && pipe->value[2] < top_herb )
	{
	    int sn		= pipe->value[2] + TYPE_HERB;
	    SKILLTYPE *skill	= get_skilltype( sn );

	    WAIT_STATE( ch, skill->beats );
	    if ( skill->spell_fun )
		obj_cast_spell( sn, UMAX(pipe->value[5], 25),
			ch, ch, pipe );
	    if ( obj_extracted( pipe ) )
		return;
	}
       /*
	else
	    bug( "do_smoke: bad herb type %d", pipe->value[2] );
        */
	SET_BIT( pipe->value[3], PIPE_HOT );
	if ( --pipe->value[1] < 1 )
	{
	   REMOVE_BIT( pipe->value[3], PIPE_LIT );
	   SET_BIT( pipe->value[3], PIPE_DIRTY );
	   SET_BIT( pipe->value[3], PIPE_FULLOFASH );
           if( pipe->item_type == ITEM_CIGAR )
              make_butt( pipe );
	}
    }
}

void do_light( CHAR_DATA *ch, char *argument )
{
    OBJ_DATA *pipe;
    char arg[MAX_INPUT_LENGTH];

    one_argument( argument, arg );
    if ( arg[0] == '\0' )
    {
	send_to_char( "Light what?\n\r", ch );
	return;
    }

    if ( ms_find_obj(ch) )
	return;

    if ( (pipe = get_obj_here( ch, arg )) == NULL )
    {
	send_to_char( "You can't find that.\n\r", ch );
	return;
    }
    if ( pipe->item_type != ITEM_PIPE && pipe->item_type != ITEM_CIGAR )
    {
	send_to_char( "You can't light that.\n\r", ch );
	return;
    }
    separate_obj( pipe );
    if ( !IS_SET( pipe->value[3], PIPE_LIT ) )
    {
	if ( pipe->value[1] < 1 )
	{
          if( pipe->item_type != ITEM_CIGAR )
          {
	     act( AT_ACTION, "You try to light $p, but it's empty.", ch, pipe, NULL, TO_CHAR );
	     act( AT_ACTION, "$n tries to light $p, but it's empty.", ch, pipe, NULL, TO_ROOM );
          }
          else
          {
             act( AT_ACTION, "You try to light $p, but it's already a butt.", ch, pipe, NULL, TO_CHAR );
             act( AT_ACTION, "$n tries to light $p, but it's already a butt.", ch, pipe, NULL, TO_ROOM );
          }
	  return;
	}
	act( AT_ACTION, "You carefully light $p.", ch, pipe, NULL, TO_CHAR );
	act( AT_ACTION, "$n carefully lights $p.", ch, pipe, NULL, TO_ROOM );
	SET_BIT( pipe->value[3], PIPE_LIT );
	return;
    }
    send_to_char( "It's already lit.\n\r", ch );
}

#ifndef LIQUIDSYSTEM
void do_empty( CHAR_DATA *ch, char *argument )
{
    OBJ_DATA *obj;
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];

    argument = one_argument( argument, arg1 );
    argument = one_argument( argument, arg2 );
    if ( !str_cmp( arg2, "into" ) && argument[0] != '\0' )
	argument = one_argument( argument, arg2 );

    if ( arg1[0] == '\0' )
    {
	send_to_char( "Empty what?\n\r", ch );
	return;
    }
    if ( ms_find_obj(ch) )
	return;

    if ( (obj = get_obj_carry( ch, arg1 )) == NULL )
    {
	send_to_char( "You aren't carrying that.\n\r", ch );
	return;
    }
    if ( obj->count > 1 )
      separate_obj(obj);

    switch( obj->item_type )
    {
	default:
	  act( AT_ACTION, "You shake $p in an attempt to empty it...", ch, obj, NULL, TO_CHAR );
	  act( AT_ACTION, "$n begins to shake $p in an attempt to empty it...", ch, obj, NULL, TO_ROOM );
	  return;
	case ITEM_PIPE:
	  act( AT_ACTION, "You gently tap $p and empty it out.", ch, obj, NULL, TO_CHAR );
	  act( AT_ACTION, "$n gently taps $p and empties it out.", ch, obj, NULL, TO_ROOM );
	  REMOVE_BIT( obj->value[3], PIPE_FULLOFASH );
	  REMOVE_BIT( obj->value[3], PIPE_LIT );
	  obj->value[1] = 0;
	  return;
	case ITEM_DRINK_CON:
	  if ( obj->value[1] < 1 )
	  {
		send_to_char( "It's already empty.\n\r", ch );
		return;
	  }
	  act( AT_ACTION, "You empty $p.", ch, obj, NULL, TO_CHAR );
	  act( AT_ACTION, "$n empties $p.", ch, obj, NULL, TO_ROOM );
	  obj->value[1] = 0;
	  return;
	case ITEM_CONTAINER:
	  if ( IS_SET(obj->value[1], CONT_CLOSED) )
	  {
		act( AT_PLAIN, "The $d is closed.", ch, NULL, obj->name, TO_CHAR );
		return;
	  }
	  if ( !obj->first_content )
	  {
		send_to_char( "It's already empty.\n\r", ch );
		return;
	  }
	  if ( arg2[0] == '\0' )
	  {
		if ( IS_SET( ch->in_room->room_flags, ROOM_NODROP )
		|| ( !IS_NPC(ch) &&  IS_SET( ch->act, PLR_LITTERBUG ) ) )
		{
		       set_char_color( AT_MAGIC, ch );
		       send_to_char( "A magical force stops you!\n\r", ch );
		       set_char_color( AT_TELL, ch );
		       send_to_char( "Someone tells you, 'No littering here!'\n\r", ch );
		       return;
		}
		if ( IS_SET( ch->in_room->room_flags, ROOM_NODROPALL ) )
		{
		   send_to_char( "You can't seem to do that here...\n\r", ch );
		   return;
		}
		if ( empty_obj( obj, NULL, ch->in_room ) )
		{
		    act( AT_ACTION, "You empty $p.", ch, obj, NULL, TO_CHAR );
		    act( AT_ACTION, "$n empties $p.", ch, obj, NULL, TO_ROOM );
		    if ( IS_SET( sysdata.save_flags, SV_DROP ) )
			save_char_obj( ch );
		}
		else
		    send_to_char( "Hmmm... didn't work.\n\r", ch );
	  }
	  else
	  {
		OBJ_DATA *dest = get_obj_here( ch, arg2 );

		if ( !dest )
		{
		    send_to_char( "You can't find it.\n\r", ch );
		    return;
		}
		if ( dest == obj )
		{
		    send_to_char( "You can't empty something into itself!\n\r", ch );
		    return;
		}
		if ( dest->item_type != ITEM_CONTAINER )
		{
		    send_to_char( "That's not a container!\n\r", ch );
		    return;
		}
		if ( IS_SET(dest->value[1], CONT_CLOSED) )
		{
		    act( AT_PLAIN, "The $d is closed.", ch, NULL, dest->name, TO_CHAR );
		    return;
		}
		separate_obj( dest );
		if ( empty_obj( obj, dest, NULL ) )
		{
		    act( AT_ACTION, "You empty $p into $P.", ch, obj, dest, TO_CHAR );
		    act( AT_ACTION, "$n empties $p into $P.", ch, obj, dest, TO_ROOM );
		    if ( !dest->carried_by
		    &&    IS_SET( sysdata.save_flags, SV_PUT ) )
			save_char_obj( ch );
		}
		else
		    act( AT_ACTION, "$P is too full.", ch, obj, dest, TO_CHAR );
	  }
	  return;
    }
}
#endif
 
/*
 * Apply a salve/ointment					-Thoric
 */
void do_apply( CHAR_DATA *ch, char *argument )
{
    OBJ_DATA *obj;
    ch_ret retcode;
    int chance;

    if ( argument[0] == '\0' )
    {
	send_to_char( "Apply what?\n\r", ch );
	return;
    }

    if ( ms_find_obj(ch) )
	return;

    if ( ( obj = get_obj_carry( ch, argument ) ) == NULL )
    {
	send_to_char( "You do not have that.\n\r", ch );
	return;
    }

    if ( obj->item_type != ITEM_SALVE )
    {
	act( AT_ACTION, "$n starts to rub $p on $mself...",  ch, obj, NULL, TO_ROOM );
	act( AT_ACTION, "You try to rub $p on yourself...", ch, obj, NULL, TO_CHAR );
	return;
    }
    chance = IS_NPC(ch) ? 100
                        : get_skill_percent(ch, gsn_salves);
    if( number_percent() > chance )
    {
        send_to_char( "You're not quite sure where to apply it.\n\r", ch );
        learn_from_failure( ch, gsn_salves );
        return;
    }
    separate_obj( obj );

    --obj->value[1];
    if ( !oprog_use_trigger( ch, obj, NULL, NULL, NULL ) )
    {
	if ( !obj->action_desc || obj->action_desc[0]=='\0' )
	{
	    act( AT_ACTION, "$n rubs $p onto $s body.",  ch, obj, NULL, TO_ROOM );
	    if ( obj->value[1] <= 0 )
		act( AT_ACTION, "You apply the last of $p onto your body.", ch, obj, NULL, TO_CHAR );
	    else
		act( AT_ACTION, "You apply $p onto your body.", ch, obj, NULL, TO_CHAR );
	}
	else
	    actiondesc( ch, obj, NULL ); 
    }

    WAIT_STATE( ch, obj->value[2] + PULSE_VIOLENCE );
    retcode = obj_cast_spell( obj->value[4], obj->value[0], ch, ch, obj );
    if ( retcode == rNONE )
	retcode = obj_cast_spell( obj->value[5], obj->value[0], ch, ch, obj );

    if ( !obj_extracted(obj) && obj->value[1] <= 0 )
	extract_obj( obj );
    learn_from_success( ch, gsn_salves );
    return;
}

void actiondesc( CHAR_DATA *ch, OBJ_DATA *obj, void *vo )
{
    char charbuf[MAX_STRING_LENGTH];
    char roombuf[MAX_STRING_LENGTH];
    char *srcptr = obj->action_desc;
    char *charptr = charbuf;
    char *roomptr = roombuf;
    const char *ichar;
    const char *iroom;

while ( *srcptr != '\0' )
{
  if ( *srcptr == '$' ) 
  {
    srcptr++;
    switch ( *srcptr )
    {
      case 'e':
        ichar = "you";
        iroom = "$e";
        break;

      case 'm':
        ichar = "you";
        iroom = "$m";
        break;

      case 'n':
        ichar = "you";
        iroom = "$n";
        break;

      case 's':
        ichar = "your";
        iroom = "$s";
        break;

      /*case 'q':
        iroom = "s";
        break;*/

      default: 
        srcptr--;
        *charptr++ = *srcptr;
        *roomptr++ = *srcptr;
        break;
    }
  }
  else if ( *srcptr == '%' && *++srcptr == 's' ) 
  {
    ichar = "You";
    iroom = IS_NPC( ch ) ? ch->short_descr : ch->name;
  }
  else
  {
    *charptr++ = *srcptr;
    *roomptr++ = *srcptr;
    srcptr++;
    continue;
  }

  while ( ( *charptr = *ichar ) != '\0' )
  {
    charptr++;
    ichar++;
  }

  while ( ( *roomptr = *iroom ) != '\0' )
  {
    roomptr++;
    iroom++;
  }
  srcptr++;
}

*charptr = '\0';
*roomptr = '\0';

/*
sprintf( buf, "Charbuf: %s", charbuf );
log_string_plus( buf, LOG_HIGH, LEVEL_LESSER ); 
sprintf( buf, "Roombuf: %s", roombuf );
log_string_plus( buf, LOG_HIGH, LEVEL_LESSER ); 
*/

switch( obj->item_type )
{
  case ITEM_BLOOD:
  case ITEM_FOUNTAIN:
    act( AT_ACTION, charbuf, ch, obj, ch, TO_CHAR );
    act( AT_ACTION, roombuf, ch, obj, ch, TO_ROOM );
    return;

  case ITEM_DRINK_CON:
    act( AT_ACTION, charbuf, ch, obj, liq_table[obj->value[2]].liq_name, TO_CHAR );
    act( AT_ACTION, roombuf, ch, obj, liq_table[obj->value[2]].liq_name, TO_ROOM );
    return;

  case ITEM_PIPE:
    return;

  case ITEM_ARMOR:
  case ITEM_WEAPON:
  case ITEM_LIGHT:
    act( AT_ACTION, charbuf, ch, obj, ch, TO_CHAR );
    act( AT_ACTION, roombuf, ch, obj, ch, TO_ROOM );
    return;
 
  case ITEM_FOOD:
  case ITEM_PILL:
    act( AT_ACTION, charbuf, ch, obj, ch, TO_CHAR );
    act( AT_ACTION, roombuf, ch, obj, ch, TO_ROOM );
    return;

  default:
    return;
}
return;
}

void do_hail( CHAR_DATA *ch , char *argument )
{
    int vnum;
    ROOM_INDEX_DATA *room;
    ROOM_INDEX_DATA *ex_room; /* Extra Room for swapping purpose. Used for finding the closet vnum to which to hail. */
    if ( !ch->in_room )
       return;

    if ( ch->position < POS_FIGHTING )
    {
       send_to_char( "You might want to stop fighting first!\n\r", ch );
       return;
    }
    
    if ( ch->position < POS_STANDING )
    {
       send_to_char( "You might want to stand up first!\n\r", ch );
       return;
    }
    
    if ( IS_SET( ch->in_room->room_flags , ROOM_INDOORS ) )
    {
       send_to_char( "Go outside first maybe?\n\r", ch );
       return;
    }

    if ( IS_SET( ch->in_room->room_flags, ROOM_NO_RECALL))
    {
       send_to_char("Speeders don't come around here, you are on your own.\n\r", ch);
       return;
    }

    if ( IS_SET( ch->in_room->room_flags , ROOM_SPACECRAFT ) )
    {
       send_to_char( "You can't do that on spacecraft!\n\r", ch );
       return;
    }

    if ( ch->gold < 20  )
    {
       send_to_char( "You don't have enough credits!\n\r", ch );
       return;
    }

    vnum = ch->in_room->vnum;
    ex_room = NULL;

    for ( vnum = ch->in_room->area->low_r_vnum  ;  vnum <= ch->in_room->area->hi_r_vnum  ;  vnum++ )
    {
            room = get_room_index ( vnum );
            /* Is it acceptable? */
            if ( room != NULL )
	    {/* Hotel Bit. */
             if (   IS_SET(room->room_flags, ROOM_HOTEL )     && !IS_SET(room->room_flags, ROOM_PLR_HOME)
                && !IS_SET(room->room_flags, ROOM_EMPTY_HOME) && !IS_SET(room->room_flags, ROOM_NO_RECALL)
                && !IS_SET(room->room_flags, ROOM_SPACECRAFT ) )
                {
                   if(ex_room == NULL) /* If there was not a place before there is now. */
                     ex_room = room;
                   else /* If there was another place. */
                   { /* Is it a closer? By vnum # not actual location. Should be correct however. */
                      if(abs(ex_room->vnum - ch->in_room->vnum) > abs(room->vnum - ch->in_room->vnum) )
                         ex_room = room; /* If its closer thats where we want to go. */
                   }
                }       
	    }
    }
    
    if ( ex_room == NULL )
    {
       send_to_char( "There doesn't seem to be any speeders nearby!\n\r", ch );
       return;
    }
    
    ch->gold -= 20;
    
    act( AT_ACTION, "$n hails a speederbike, and drives off to seek shelter.", ch, NULL, NULL,  TO_ROOM );

    char_from_room( ch );
    char_to_room( ch, ex_room );
   
    send_to_char( "A speederbike picks you up and drives you to a safe location.\n\rYou pay the driver 20 credits.\n\r\n\n" , ch );
    act( AT_ACTION, "$n $T", ch, NULL, "arrives on a speederbike, gets off and pays the driver before it leaves.",  TO_ROOM );                              
    do_look( ch, "auto" );
   
}

void do_train( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *mob;
    bool tfound = FALSE;
    bool successful = FALSE;
    
    if ( IS_NPC(ch) )
	return;

    strcpy( arg, argument );    
    
    switch( ch->substate )
    { 
    	default:

	    	if ( arg[0] == '\0' )
                {
                   send_to_char( "Train what?\n\r", ch );
	           send_to_char( "\n\rChoices: strength, intelligence, wisdom, dexterity, constitution or charisma\n\r", ch );
	           return;	
                }
    
	    	if ( !IS_AWAKE(ch) )
	    	{
	          send_to_char( "In your dreams, or what?\n\r", ch );
	          return;
	    	}

	    	for ( mob = ch->in_room->first_person; mob; mob = mob->next_in_room )
	       	   if ( IS_NPC(mob) && IS_SET(mob->act, ACT_TRAIN) )
	           {
	              tfound = TRUE;
	    	      break;
                   }
            
	    	if ( (!mob) || (!tfound) )
	    	{
	          send_to_char( "You can't do that here.\n\r", ch );
	          return;
	    	}

	        if ( str_cmp( arg, "str" ) && str_cmp( arg, "strength" )
	        && str_cmp( arg, "dex" ) && str_cmp( arg, "dexterity" )
                && str_cmp( arg, "con" ) && str_cmp( arg, "constitution" )
                && str_cmp( arg, "cha" ) && str_cmp( arg, "charisma" )
                && str_cmp( arg, "wis" ) && str_cmp( arg, "wisdom" )
                && str_cmp( arg, "int" ) && str_cmp( arg, "intelligence" ) )
                {
                    do_train ( ch , "" );
                    return;
                }	        
                
                if ( !str_cmp( arg, "str" ) || !str_cmp( arg, "strength" ) )
                {
                      if( mob->perm_str <= ch->perm_str
                  ||  ch->perm_str >= 20 + race_table[ch->race]->att_bonuses[ATTRIBUTE_STR]
                  ||  ch->perm_str >= 40 )
                      {
                          act( AT_TELL, "$n tells you 'I cannot help you... you are already stronger than I.'",
		             mob, NULL, ch, TO_VICT );
		          return;
                      }
                      send_to_char("&GYou begin your weight training.\n\r", ch);
                }
          	if ( !str_cmp( arg, "dex" ) || !str_cmp( arg, "dexterity" ) )
	    	{
                      if( mob->perm_dex <= ch->perm_dex
                  ||  ch->perm_dex >= 20 + race_table[ch->race]->att_bonuses[ATTRIBUTE_DEX]
                  ||  ch->perm_dex >= 40 )
                      {
                          act( AT_TELL, "$n tells you 'I cannot help you... you are already more dextrous than I.'",
		             mob, NULL, ch, TO_VICT );
		          return;
                      }
                      send_to_char("&GYou begin to work at some challenging tests of coordination.\n\r", ch);
                }
          	if ( !str_cmp( arg, "int" ) || !str_cmp( arg, "intelligence" ) )
    		{
                      if( mob->perm_int <= ch->perm_int
                  ||  ch->perm_int >= 20 + race_table[ch->race]->att_bonuses[ATTRIBUTE_INT]
                  ||  ch->perm_int >= 40 )
                      {
                          act( AT_TELL, "$n tells you 'I cannot help you... you are already more educated than I.'",
		             mob, NULL, ch, TO_VICT );
		          return;
                      }
                      send_to_char("&GYou begin your studies in an effort to become educated.\n\r", ch);
                }
          	if ( !str_cmp( arg, "wis" ) || !str_cmp( arg, "wisdom" ) )
    		{
                      if( mob->perm_wis <= ch->perm_wis
                  ||  ch->perm_wis >= 20 + race_table[ch->race]->att_bonuses[ATTRIBUTE_WIS]
                  ||  ch->perm_wis >= 40 )
                      {
                          act( AT_TELL, "$n tells you 'I cannot help you... you are already far wiser than I.'",
		             mob, NULL, ch, TO_VICT );
		          return;
                      }
                      send_to_char("&GYou begin contemplating several historical documents in an effort to gain wisdom.\n\r", ch);
                }
          	if ( !str_cmp( arg, "con" ) || !str_cmp( arg, "constitution" ) )
    		{
                      if( mob->perm_con <= ch->perm_con
                  ||  ch->perm_con >= 20 + race_table[ch->race]->att_bonuses[ATTRIBUTE_CON]
                  ||  ch->perm_con >= 40 )
                      {
                          act( AT_TELL, "$n tells you 'I cannot help you... you are already healthier than I.'",
		             mob, NULL, ch, TO_VICT );
		          return;
                      }
                      send_to_char("&GYou begin your endurance training.\n\r", ch);
                }
          	if ( !str_cmp( arg, "cha" ) || !str_cmp( arg, "charisma" ) )
            	{
                      if( mob->perm_cha <= ch->perm_cha
                  ||  ch->perm_cha >= 20 + race_table[ch->race]->att_bonuses[ATTRIBUTE_CHA]
                  ||  ch->perm_cha >= 40 )
                      {
                          act( AT_TELL, "$n tells you 'I cannot help you... you already are more charming than I.'",
		             mob, NULL, ch, TO_VICT );
		          return;
                      }
                      send_to_char("&GYou begin lessons in maners and ettiquite.\n\r", ch);
                }
            	add_timer ( ch , TIMER_DO_FUN , 2 , do_train , 1 );
    	    	ch->dest_buf = str_dup(arg);
    	    	return;
    	
    	case 1:
    		if ( !ch->dest_buf )
    		   return;
    		strcpy(arg, ch->dest_buf);
    		DISPOSE( ch->dest_buf);
    		break;
    		
    	case SUB_TIMER_DO_ABORT:
    		DISPOSE( ch->dest_buf );
    		ch->substate = SUB_NONE;
    	        send_to_char("&RYou fail to complete your training.\n\r", ch);
    		return;
    }
    
    ch->substate = SUB_NONE;
    
    if ( number_bits ( 2 ) == 0 )
    {
        successful = TRUE;
    }
    
    if ( !str_cmp( arg, "str" ) || !str_cmp( arg, "strength" ) )
    {
        if ( !successful )
        {
             send_to_char("&RYou feel that you have wasted alot of energy for nothing...\n\r", ch);
             return;	
        } 
        send_to_char("&GAfter much exercise you feel a little stronger.\n\r", ch);
    	ch->perm_str++;
    	return;
    }
    
    if ( !str_cmp( arg, "dex" ) || !str_cmp( arg, "dexterity" ) )
    {
        if ( !successful )
        {
             send_to_char("&RAfter all that training you still feel like a clutz...\n\r", ch);
             return;	
        } 
        send_to_char("&GAfter working hard at many challenging tasks you feel a bit more coordinated.\n\r", ch);
    	ch->perm_dex++;
    	return;
    }
    
    if ( !str_cmp( arg, "int" ) || !str_cmp( arg, "intelligence" ) )
    {
        if ( !successful )
        {
             send_to_char("&RHitting the books leaves you only with sore eyes...\n\r", ch);
             return;	
        } 
        send_to_char("&GAfter much study you feel a lot more knowledgeable.\n\r", ch);
    	ch->perm_int++;
    	return;
    }
    
    if ( !str_cmp( arg, "wis" ) || !str_cmp( arg, "wisdom" ) )
    {
        if ( !successful )
        {
             send_to_char("&RStudying the historical documents has left you more confused than wise...\n\r", ch);
             return;	
        } 
        send_to_char("&GAfter contemplating several seemingly meaningless events you suddenly \n\rreceive a flash of insight into the workings of the universe.\n\r", ch);
    	ch->perm_wis++;
    	return;
    }
    
    if ( !str_cmp( arg, "con" ) || !str_cmp( arg, "constitution" ) )
    {
        if ( !successful )
        {
             send_to_char("&RYou spend a long aerobics session exercising very hard but finish \n\rfeeling only tired and out of breath....\n\r", ch);
             return;	
        } 
        send_to_char("&GAfter a long tiring exercise session you feel much healthier than before.\n\r", ch);
    	ch->perm_con++;
    	return;
    }
    
    
    if ( !str_cmp( arg, "cha" ) || !str_cmp( arg, "charisma" ) )
    {
        if ( !successful )
        {
             send_to_char("&RYou finish your self improvement session feeling a little depressed.\n\r", ch);
             return;	
        } 
        send_to_char("&GYou spend some time focusing on how to improve your personality and feel \n\rmuch better about yourself and the ways others see you.\n\r", ch);
    	ch->perm_cha++;
    	return;
    }
    	
}

void do_suicide( CHAR_DATA *ch, char *argument )
{
        char  logbuf[MAX_STRING_LENGTH];
        char buf[MAX_STRING_LENGTH];

        if ( IS_NPC(ch) || !ch->pcdata )
        {
            send_to_char( "Yeah right!\n\r", ch );
	    return;
        }
        if( IS_SET(ch->pcdata->flags, PCFLAG_UNAUTHED ) )
        {
            send_to_char( "&RUnauthorized people cannot suicide. Simply quit.\n\r", ch);
            return;
        }
        if ( argument[0] == '\0' )
        {
            send_to_char( "&RIf you really want to delete this character type suicide and your password.\n\r", ch );
	    return;
        }
        
        if ( strcmp( crypt( argument, ch->pcdata->pwd ), ch->pcdata->pwd ) )
	{
	    send_to_char( "Sorry wrong password.\n\r", ch );
	    sprintf( logbuf , "%s attempting to commit suicide... WRONG PASSWORD!, What an idiot!!!" , ch->name );
	    log_string( logbuf );
	    return;
	}

       act( AT_BLOOD, "With a sad determination and trembling hands you slit your own throat!",  ch, NULL, NULL, TO_CHAR    );
       act( AT_BLOOD, "Cold shivers run down your spine as you watch $n slit $s own throat!",  ch, NULL, NULL, TO_ROOM );
       sprintf( buf, "%s is dead!!! (Suicide)", ch->name);
       echo_to_all( AT_RED, buf, 0);
       sprintf( logbuf, "%s: suicide", ch->name);
       log_string(logbuf);
       set_cur_char(ch);
       raw_kill( ch, ch );
}

void do_bank( CHAR_DATA *ch, char *argument )
{
    char buf[MAX_STRING_LENGTH];
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    char arg3[MAX_INPUT_LENGTH];
    long amount = 0;
    CHAR_DATA *victim;
    
    argument = one_argument( argument , arg1 );
    argument = one_argument( argument , arg2 );
    argument = one_argument( argument , arg3 );
    
    if ( IS_NPC(ch) || !ch->pcdata )
       return;
    
    if (!ch->in_room || !IS_SET(ch->in_room->room_flags, ROOM_BANK) )
    {
       send_to_char( "You must be in a bank to do that!\n\r", ch );
       return;
    }

    if ( arg1[0] == '\0' )
    {
       send_to_char( "Usage: BANK <deposit|withdraw|balance|transfer> [amount] [person]\n\r", ch );
       return;
    }

    if (arg2[0] != '\0' )
        amount = atoi(arg2);

    if ( !str_prefix( arg1 , "deposit" ) )
    {
       if ( amount  <= 0 )
       {
          send_to_char( "You may only deposit amounts greater than zero.\n\r", ch );
          do_bank( ch , "" );
          return;
       }
       
       if ( ch->gold < amount )
       {
          send_to_char( "You don't have that many credits on you.\n\r", ch );
          return;
       }
       
       ch->gold -= amount;
       ch->pcdata->bank += amount;
       
       ch_printf( ch , "You deposit %ld credits into your account.\n\r" ,amount );
       return;
    }
    else if ( !str_prefix( arg1 , "withdraw" ) )
    {
       if ( amount  <= 0 )
       {
          send_to_char( "You may only withdraw amounts greater than zero.\n\r", ch );
          do_bank( ch , "" );
          return;
       }
     
       if ( ch->pcdata->bank < amount )
       {
          send_to_char( "You don't have that many credits in your account.\n\r", ch );
          return;
       }

       ch->gold += amount;
       ch->pcdata->bank -= amount;
       
       ch_printf( ch , "You withdraw %ld credits from your account.\n\r" ,amount );
       return;

  if ( !str_cmp( arg1, "transfer" ) )
  {
    CHAR_DATA *victim;
    char arg2[MAX_INPUT_LENGTH];
    char arg3[MAX_INPUT_LENGTH];
    
    argument = one_argument( argument, arg2 );
    argument = one_argument( argument, arg3 );
    
    if ( arg2 == '\0' || arg3 == '\0' )
    {
      send_to_char( "Transfer How Much to Whom?\n\r", ch );
      return;
    }
    if ( str_cmp( arg2, "all" ) && !is_number( arg2 ) )
    {
      send_to_char( "Please Use A Specific Amount\n\r", ch );
      return;
    }
    
    if ( !( victim = get_char_world( ch, arg3 ) ) )
    {
      sprintf( buf, "%s %s could not be located.", ch->name, capitalize(arg3) );
      send_to_char( buf, ch);
      return;
    }
    
    if ( IS_NPC( victim ) )
    {
      send_to_char( "Sorry, No Mobs Allowed!\n\r", ch );
      return;
    }
    
    if ( !str_cmp( arg2, "all" ) )
      amount = ch->pcdata->bank;
    else
      amount = atoi( arg2 );
    
    if ( amount > ch->pcdata->bank )
    {
      send_to_char( "You don't have that many credits on you.\n\r", ch );
      return;
    }
    
    if ( amount <= 0 )
    {
      send_to_char( "Try Entering A Value Above 0\n\r", ch );
      return;
    }
    
    ch->pcdata->bank     -= amount;
    victim->pcdata->bank += amount;
    sprintf( buf, "You transfer %ld gold coin%s to %s's bank account.\n\r", amount, (amount != 1) ? "s" : "", victim->name );
    send_to_char( buf, ch );
    sprintf( buf, "%s just transferred %ld gold coin%s to your bank account.\n\r", ch->name, amount, (amount != 1) ? "s" : "" );
    send_to_char( buf, victim );
    return;
   }
  

    }
    else if ( !str_prefix( arg1 , "balance" ) )
    {
        ch_printf( ch , "You have %ld credits in your account.\n\r" , ch->pcdata->bank );
        return; 
    }

	// Bank transfer by Parnic
    else if ( !str_prefix( arg1 , "transfer" ) )
    {
       if ( amount  <= 0 )
       {
          send_to_char( "You may only transfer amounts greater than zero.\n\r", ch );
          do_bank( ch , "" );
          return;
       }

	if ( ( victim = get_char_world( ch, arg3 ) ) == NULL )
    	{
	    send_to_char( "They aren't here.\n\r", ch );
	    return;
    	}

       if ( ch->pcdata->bank < amount )
       {
          send_to_char( "You don't have that many credits in the bank.\n\r", ch );
          return;
       }
       
       ch->pcdata->bank -= amount;
       victim->pcdata->bank += amount;
       
	 if ( amount == 1 )
	 {
           ch_printf( ch , "You deposit %ld credit into %s's account.\n\r" ,amount , victim->name );
	     ch_printf( victim , "%s deposits %ld credit into your account.\n\r" , ch->name , amount );
           return;
	 }

	 else
	 {
	     ch_printf( ch , "You deposit %ld credits into %s's account.\n\r" ,amount , victim->name );
	     ch_printf( victim , "%s deposits %ld credits into your account.\n\r" , ch->name , amount );
           return;
 	 }
    }

    else
    {
      do_bank( ch , "" );
      return;
    }
    
        
}


/* Parnic's NEW abdicate, Inserted by Raijen */

void do_abdicate ( CHAR_DATA *ch, char *argument )
{
    char buf [MAX_STRING_LENGTH];
    CLAN_DATA *clan;
        
    clan = ch->pcdata->clan;
        
    if( !ch->pcdata->clan )
    {
        send_to_char( "Huh?\n\r", ch );
        return;
    }
        
    if( str_cmp(clan->leader, ch->name) )
    {
        send_to_char( "You're not the leader of your clan!\n\r", ch );
        return;
    }
 
    if( !str_cmp(clan->leader, ch->name) )
    {
        if ( ch->speaking & LANG_CLAN )
          ch->speaking = LANG_BASIC;
        update_roster( ch, REMOVE_ROSTER );
        REMOVE_BIT( ch->speaks, LANG_CLAN );
        STRFREE( clan->leader );
        clan->leader = STRALLOC("");
        ch->pcdata->clan = NULL;
        STRFREE(ch->pcdata->clan_name);
        ch->pcdata->clan_name = STRALLOC( "" );
        DISPOSE( ch->pcdata->bestowments );   
        ch->pcdata->bestowments = str_dup("");
    
        send_to_char( "Position abdciated.\n\r", ch );
        sprintf( buf, "%s has abdicated their position in %s!", ch->name, clan->name );
        echo_to_all( AT_RED , buf, 0 );
        save_clan( clan );
        save_char_obj( ch );
        return;
    }
}

ALIAS_DATA *find_alias( CHAR_DATA *ch, char *argument )
{
    ALIAS_DATA *pal;
    char buf[MAX_INPUT_LENGTH];
    
    if (!ch || !ch->pcdata)
        return(NULL);
    
    one_argument(argument, buf);
    
    for (pal=ch->pcdata->first_alias;pal;pal=pal->next)
        if ( !str_prefix(buf, pal->name) )
            return(pal);
    
    return(NULL);
}

void do_alias( CHAR_DATA *ch, char *argument )
{
    ALIAS_DATA *pal = NULL;
    char arg[MAX_INPUT_LENGTH];
    char *p;
    
    if( IS_NPC(ch) )
        return;

    for( p = argument; *p != '\0'; p++ )
    {
       if ( *p == '~' )
 	 {
	    send_to_char( "Command not acceptable, cannot use the ~ character.\n\r", ch );
	    return;
	 }
    }

    argument = one_argument(argument, arg);
    
    if ( !*arg ) 
    {
        if( !ch->pcdata->first_alias )
        {
            send_to_char( "You have no aliases defined!\n\r", ch );
            return;
        }
        pager_printf( ch, "%-20s What it does\n\r", "Alias" );
        for( pal = ch->pcdata->first_alias; pal; pal = pal->next )
            pager_printf( ch, "%-20s %s\n\r", pal->name, pal->cmd );
        return;
    }
    
    if ( !*argument )
    {
        if ( (pal = find_alias(ch, arg)) != NULL )
        {
            DISPOSE(pal->name);
            DISPOSE(pal->cmd);
            UNLINK(pal, ch->pcdata->first_alias, ch->pcdata->last_alias, next, prev);
            DISPOSE(pal);
            send_to_char("Deleted Alias.\n\r", ch);
        } 
	  else
            send_to_char("That alias does not exist.\n\r", ch);
        return;
    }
    
    if( ( pal = find_alias( ch, arg ) ) == NULL )
    {
        CREATE( pal, ALIAS_DATA, 1 );
        pal->name = str_dup( arg );
        pal->cmd  = str_dup( argument );
        LINK( pal, ch->pcdata->first_alias, ch->pcdata->last_alias, next, prev );
        send_to_char( "Created Alias.\n\r", ch );
    } 
    else 
    {
        if( pal->cmd );
        DISPOSE( pal->cmd );
        pal->cmd  = str_dup( argument );
        send_to_char( "Modified Alias.\n\r", ch );
    }
}

void free_aliases( CHAR_DATA *ch )
{
    ALIAS_DATA *pal, *next_pal;
    
    if (!ch || !ch->pcdata)
        return;
    
    for (pal=ch->pcdata->first_alias;pal;pal=next_pal)
    {
        next_pal=pal->next;
        if (pal->name)
            DISPOSE(pal->name);
        if (pal->cmd)
            DISPOSE(pal->cmd);
        DISPOSE( pal );
    }
}

bool check_alias( CHAR_DATA *ch, char *command, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    ALIAS_DATA *alias;

    if ( (alias=find_alias(ch,command)) == NULL )
	return FALSE;

    if (!alias->cmd || !*alias->cmd)
	return FALSE;

    sprintf(arg, "%s", alias->cmd);

    if (ch->cmd_recurse==-1 || ++ch->cmd_recurse>50)
    {
	if (ch->cmd_recurse!=-1)
	{
	    send_to_char("Unable to further process command, recurses too much.\n\r", ch);
	    ch->cmd_recurse=-1;
	}
	return FALSE;
    }

    if (argument && *argument!='\0')
    {
	strcat(arg, " ");
	strcat(arg, argument);
    }

    interpret(ch, arg);
    return TRUE;
}

/* New Version- Arcturus, Old version Removed.*/
void do_changes( CHAR_DATA *ch, char *argument )
{
   char *line;
   char filename[256];
   FILE *fp;
send_to_pager_color("\n\r&RChange                                                            &w|&RDate\n\r&w", ch);
   send_to_pager_color("&B------------------------------------------------------------------&w|&B--------\n\r&w", ch);
   sprintf(filename, "%schanges.txt", SYSTEM_DIR);
   if ((fp = fopen(filename,"r")) != NULL)
   {
      while(!feof(fp))
      {
         if(feof(fp))
           break;
         line = fread_line( fp );
         pager_printf(ch, "%s\r", line);
      }
      fclose(fp);
   }
   else
   {
      send_to_char("Changes file appears to be empty, or does not exist.\n\r", ch);
      return;
   }
}

/* probably could have used the same command, as before, but was too lazy, Oldchanges it is.
 * I'm going to use it to store really old changes, in case people are still interested, the normal
 * changes list is getting a little long, and people are complaining that it is spam. ~Arcturus
 */
void do_oldchanges( CHAR_DATA *ch, char *argument )
{
   char *line;
   char filename[256];
   FILE *fp;
send_to_pager_color("\n\r&RChange                                                            &w|&RDate\n\r&w", ch);
   send_to_pager_color("&B------------------------------------------------------------------&w|&B--------\n\r&w", ch);
   sprintf(filename, "%soldchanges.txt", SYSTEM_DIR);
   if ((fp = fopen(filename,"r")) != NULL)
   {
      while(!feof(fp))
      {
         if(feof(fp))
           break;
         line = fread_line( fp );
         pager_printf(ch, "%s\r", line);
      }
      fclose(fp);
   }
   else
   {
      send_to_char("Changes file appears to be empty, or does not exist.\n\r", ch);
      return;
   }
}

/* The log in and quit messages, really is no special place for them, so this is the best I can do.
 * -Arcturus
 */
void loginmsg(CHAR_DATA *ch)
{
   DESCRIPTOR_DATA *d;
   if( !str_cmp( ch->name, "lajos" ) )
      return;
   for( d = first_descriptor; d; d = d->next )
   {
      if( d->character == ch )
         continue;
      if( d->connected != CON_PLAYING && d->connected != CON_EDITING && d->connected != CON_CRAFTING && d->connected != CON_SELF_DESTRUCT )
         continue;
      ch_printf(d->character, "&w&W[&BInfo&W]&w&z %s emerges from %s eternal slumber. &W(&CConnected&W)&w\n\r",
        is_wizvis(d->character, ch) ? ch->name : "Someone",
        ch->sex == SEX_MALE ? "his" : ch->sex == SEX_FEMALE ? "her" : "its" );
   }
   return;
}

void quitmsg(CHAR_DATA *ch)
{
   DESCRIPTOR_DATA *d;

   if( !str_cmp( ch->name, "lajos" ) )
      return;
   for( d = first_descriptor; d; d = d->next )
   {
      if( d->character == ch )
         continue;
      if( d->connected != CON_PLAYING && d->connected != CON_EDITING && d->connected != CON_CRAFTING && d->connected != CON_SELF_DESTRUCT )
         continue;
      ch_printf(d->character, "&w&W[&BInfo&W]&w&z %s collapses into %s eternal slumber. &w&W(&w&z&cDisconnected&w&W)&w\n\r",
        is_wizvis(d->character, ch) ?  ch->name : "Someone",
        ch->sex == SEX_MALE ? "his" : ch->sex == SEX_FEMALE ? "her" : "its" );
   }
   return;
}

void do_dieroll( CHAR_DATA *ch, char *argument )
{
   int die, dieroll;
   char buf[MAX_STRING_LENGTH];

   if( argument[0] == '\0')
   {
      send_to_char("&RSyntax: dieroll <number>&w\n\r", ch);
      return;
   }
   die = atoi(argument);
   if( die <= 3 || die > 500 )
   {
      send_to_char("&RDie must have 4 to 500 sides.&w\n\r", ch);
      return;
   }
   dieroll = number_range(1, die);
   sprintf(buf, "&cYou &w&zroll a &c%d &w&zsided die and it lands on &C%d&w&z.", die, dieroll);
   act( AT_PLAIN, buf, ch, NULL, NULL, TO_CHAR );
   sprintf(buf, "&c$n &w&zrolls a &c%d &w&zsided die and it lands on &C%d&w&z.", die, dieroll);
   act( AT_PLAIN, buf, ch, NULL, NULL, TO_ROOM );
   return;
}

void do_policy( CHAR_DATA *ch, char *argument )
{
   send_to_pager_color("\n\r&wThe Rules and Policies of SW:GD\n\r", ch);
   show_file(ch, POLICY_FILE );
}

/* Rolling cigars, By Arcturus */
void do_roll( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH], arg2[MAX_INPUT_LENGTH];
    char buf[MAX_STRING_LENGTH];
    bool checkzigzag, checkherb;
    OBJ_DATA *obj, *zigzag, *herb;
    OBJ_DATA *cigar;
    OBJ_INDEX_DATA *pObjIndex;

    int sn;

    argument = one_argument(argument, arg);
    strcpy(arg2, argument);

    if ( arg2[0] == '\0' )
    {
       send_to_char( "&RUsage: roll <obj> <obj>\n\r&w", ch);
       return;
    }
    checkherb = FALSE;
    checkzigzag = FALSE;
 
    if ( ( zigzag = get_obj_carry( ch, arg) ) == NULL )
    {
       send_to_char("&RYou do not have that item.&w\n\r", ch );
       return;
    }
    if(zigzag->item_type == ITEM_ZIGZAG)
       checkzigzag = TRUE;
    else if(zigzag->item_type == ITEM_HERB)
       checkherb = TRUE;
    else
    {
       send_to_char("You can't roll that.\n\r", ch);
       return;
    }

    if ( ( herb = get_obj_carry( ch, arg2) ) == NULL )
    {
       send_to_char("&RYou do not have that item.&w\n\r", ch );
       return;
    }
    if(herb->item_type == ITEM_ZIGZAG)
        checkzigzag = TRUE;
    else if( herb->item_type == ITEM_HERB )
        checkherb = TRUE;
    else
    {
        send_to_char("You can't roll that.\n\r", ch);
        return;
    }

    if ( checkherb == FALSE )
    {
       send_to_char("Roll up what?\n\r", ch );
       return;
    }

    if ( checkzigzag == FALSE )
    {
       send_to_char("Roll it up with what?\n\r", ch );
       return;
    }

    /* At this point we have both of them, so if this happens its just a simple swap for simplicity */
    if( herb->item_type == ITEM_ZIGZAG ) 
    {
        obj = herb;
        herb = zigzag;
        zigzag = obj;
    }

    if( zigzag->value[1] < 5 )
    {
       send_to_char("You don't have enough papers to roll a cigar.\n\r", ch);
       return;
    }
    if( herb->value[1] < 5 )
    {
       send_to_char("There isn't enough herb to roll a cigar.\n\r", ch);
       return;
    }
    sn = herb->value[2];
    if( !(sn >= 0 && sn < top_herb && herb_table[sn] && herb_table[sn]->name) )
    {
       bug("Invalid herb type %d.\n\r", herb->value[2] );
       return;
    }
    if ( ( pObjIndex = get_obj_index( 27 ) ) == NULL )
    {
         send_to_char( "&RThe item you are trying to create is missing from thedatabase."
                       "\n\rPlease inform the administration.\n\r", ch );
         bug("NULL OBJ, ROLL!\n\r");
         return;
    }
    cigar = create_object( pObjIndex, 100 );

    strcpy( buf, "a hand-rolled cigar of ");
    strcat( buf, herb_table[sn]->name );
    STRFREE( cigar->name );
    cigar->name = STRALLOC( stripclr( buf ) );
    STRFREE( cigar->short_descr );
    cigar->short_descr = STRALLOC( buf );
    STRFREE( cigar->description );
    strcat( buf, " was left here." );
    cigar->description = STRALLOC( buf );
    cigar->item_type = ITEM_CIGAR;
    cigar->value[0] = 5;
    cigar->value[1] = 5;
    cigar->value[2] = herb->value[2];
    cigar->value[5] = herb->value[5];
    obj_to_char( cigar, ch );
    ch_printf(ch, "You finish rolling up %s.\n\r", cigar->short_descr);
    act( AT_PLAIN, "$n rolls up $p.", ch, cigar, NULL , TO_ROOM );

    zigzag->value[1] -= 5;
    herb->value[1] -= 5;

    if( zigzag->value[1] == 0 )
    {
       send_to_char("You used your last paper.\n\r", ch);
       extract_obj( zigzag );
    }
    else
       ch_printf( ch, "You have %d papers left.\n\r", zigzag->value[1] );
    if( herb->value[1] <= 0 )
    {
       send_to_char("You used up the last portion of herb.\n\r", ch);
       extract_obj( herb );
    }
    else
       ch_printf( ch, "You still have %d ounces of herb left.\n\r", herb->value[1] );
}

void make_butt( OBJ_DATA *obj )
{
  char buf[MAX_STRING_LENGTH];

  separate_obj( obj );

  if( obj->item_type == ITEM_BUTT )
     return;
  if( obj->item_type != ITEM_CIGAR )
     return;

  if ( obj->carried_by )
  {
    act( AT_OBJECT, "$p burns out and is reduced to a butt!",
                  obj->carried_by, obj, NULL, TO_ROOM );
    act( AT_OBJECT, "$p burns out and is reduced to a butt!",
                  obj->carried_by, obj, NULL, TO_CHAR );

  }
  else if( obj->in_room && obj->in_room->first_person != NULL )
  {
    act( AT_OBJECT, "$p burns out and is reduced to a butt!",
                  obj->in_room->first_person, obj, NULL, TO_ROOM );
    act( AT_OBJECT, "$p burns out and is reduced to a butt!",
                  obj->in_room->first_person, obj, NULL, TO_CHAR );
  }
       
  sprintf( buf, "a soggy butt of %s", obj->short_descr );

  STRFREE( obj->short_descr );
  STRFREE( obj->description );
  obj->short_descr = STRALLOC( buf );
  obj->description = STRALLOC( buf );
  obj->item_type = ITEM_BUTT;
}

void load_homes( )
{
    FILE *fpList;
    char *filename;
    char homelist[256];
    char buf[MAX_STRING_LENGTH];


    first_home    = NULL;
    last_home     = NULL;

    log_string( "Loading homes..." );

    sprintf( homelist, "%shome.lst", SYSTEM_DIR );
    fclose( fpReserve );
    if ( ( fpList = fopen( homelist, "r" ) ) == NULL )
    {
        perror( homelist );
        exit( 1 );
    }
    home_num = 0;

    for ( ; ; )
    {
        filename = feof( fpList ) ? "$" : fread_word( fpList );
        if ( filename[0] == '$' )
          break;

        if ( !load_home( filename ) )
        {
          sprintf( buf, "Cannot load home file: %s", filename );
          bug( buf, 0 );
        }
    }
    fclose( fpList );
    log_string(" Done player homes." );
    fpReserve = fopen( NULL_FILE, "r" );
    return;
}

void save_home( CHAR_DATA *ch )
{
   HOME_DATA *home;

   if( IS_NPC(ch) )
      return;

   /* Old version
   if( ch->plr_home )
   {
      save_home_data( ch->plr_home );
      return;
   }
   home = get_home_by_name( ch->name );
   if( home )
   {
      ch->plr_home = home;
      save_home_data( home );
   }
   */
   for( home = first_home; home; home = home->next )
   {
       if( !str_cmp( home->player, ch->name ) )
           save_home_data( home );
   }
   return;
}

void save_all_homes( )
{
   HOME_DATA *home;

   save_home_list();
   for( home = first_home; home; home = home->next )
      save_home_data( home );
   return;
}

void save_home_list( )
{
   FILE *fp; 
   HOME_DATA *home;
   char filename[256];
   char buf[MAX_INPUT_LENGTH];

   sprintf( filename, "%shome.lst", SYSTEM_DIR );

   if ( ( fp = fopen( filename, "w" ) ) != NULL )
   {
      for( home = first_home; home; home = home->next )
      {
         sprintf( buf, "%s%d\n", HOME_DIR, home->idnum );
         fprintf( fp, buf );
      }
      fprintf( fp, "$" );
      fclose( fp );
   }
   return;
}

HOME_DATA *get_home_by_name( char *name )
{
   HOME_DATA *home;

   for( home = first_home; home; home = home->next )
   {
      if( !str_cmp( home->player, name ) )
         return home;
   }
   return NULL;
}

HOME_DATA *get_home_by_vnum( int vnum )
{
   HOME_DATA *home;
   for( home = first_home; home; home = home->next )
   {
      if( home->firstroom <= vnum && home->lastroom >= vnum )
         return home;
   }
   return NULL;
}

HOME_DATA *get_home_by_idnum( int id )
{
   HOME_DATA *home;
   for( home = first_home; home; home = home->next )
   {
      if( home->idnum == id )
         return home;
   }
   return NULL;
}

bool valid_home( int vnum )
{
   if( get_home_by_vnum( vnum ) )
      return TRUE;
   return FALSE;
}

void save_home_data( HOME_DATA *home )
{
   char filename[256];
   FILE *fp;
   OBJ_DATA *contents;
   ROOM_INDEX_DATA *room;
   int x;

   sprintf( filename, "%s%d", HOME_DIR, home->idnum );
   if ( ( fp = fopen( filename, "w" ) ) != NULL )
   {
      fprintf( fp, "#FIRSTROOM %d\n", home->firstroom );
      fprintf( fp, "#LASTROOM %d\n",  home->lastroom );
      fprintf( fp, "#ACCOUNT %s~\n", home->account );
      fprintf( fp, "#PLAYER %s~\n",  home->player );
      for( x = home->firstroom; x <= home->lastroom; x++ )
      {
         room = get_room_index( x );
         if( room && !IS_SET( room->room_flags, ROOM_EMPTY_HOME ) )
         {
            fprintf( fp, "#ROOM\n" );
            fprintf( fp, "Vnum %d\n", x );
            contents = room->last_content;
            if (contents)
               fwrite_obj(supermob, contents, fp, 0, OS_CARRY );
            fprintf( fp, "End\n\n" );
         }
      }
      fprintf( fp, "#END\n" );
      fclose( fp );
   }
}

bool load_home( char *homefile )
{
    char filename[256];
    HOME_DATA *home;
    FILE *fp;
    bool found_home = FALSE;

    found_home = FALSE;
    sprintf( filename, "%s", homefile );

    if ( ( fp = fopen( filename, "r" ) ) != NULL )
    {
        int iNest;
        CREATE( home, HOME_DATA, 1 );
        found_home = TRUE;
        LINK( home, first_home, last_home, next, prev );
        home->firstroom = 0;
        home->lastroom = 0;
        home->idnum = home_num++;
        for ( iNest = 0; iNest < MAX_NEST; iNest++ )
            rgObjNest[iNest] = NULL;
        for ( ; ; )
        {

            char letter;
            char *word;

            letter = fread_letter( fp );
            if ( letter == '*' )
            {
                fread_to_eol( fp );
                continue;
            }

            if ( letter != '#' )
            {
                bug( "Load_home_file %s letter %c: # not found.", filename, letter );
                break;
            }

            word = fread_word( fp );

            if ( !str_cmp( word, "ROOM" ) )       /* Objects      */
               fread_home_room( home, fp );
            else if( !str_cmp( word, "FIRSTROOM" )) 
               home->firstroom = fread_number( fp );
            else if( !str_cmp( word, "LASTROOM" ))
               home->lastroom  = fread_number( fp );
            else if( !str_cmp( word, "ACCOUNT" ))
               home->account = fread_string_nohash( fp );
            else if( !str_cmp( word, "PLAYER" ))
               home->player  = fread_string_nohash( fp );
            else if ( !str_cmp( word, "END"    ) )       /* Done         */
               break;
            else
            if ( !str_cmp( word, "END"  ) )
                break;
            else
            {
                char buf[MAX_STRING_LENGTH];
	
                sprintf( buf, "Load_home: bad section: %s.", word );
                bug( buf, 0 );
                break;
            }
        }
        fclose( fp );
    }
    return found_home;
}

void fread_home_room( HOME_DATA *home, FILE *fp )
{
   ROOM_INDEX_DATA *room;
   OBJ_DATA *obj, *obj_next;
   char *word;
 
   bool fMatch;

   if( !home->firstroom || !home->lastroom )
      bug( "Home format incorrect, loading room without room parameters." );
   if( home->firstroom > home->lastroom )
      bug( "Home format incorrect, lastroom before firstroom." );
   
   for ( ; ; )
   {
      word   = feof( fp ) ? "End" : fread_word( fp );
      fMatch = FALSE;
       
      switch ( UPPER(word[0]) )
      {
      case '*':
          fMatch = TRUE;
          fread_to_eol( fp );
          break;
      case '#':
          if( !str_cmp( word, "#OBJECT" ) )
          {
             fread_obj  ( supermob, fp, OS_CARRY );
             fMatch = TRUE;
          }
          break;
      case 'E':
          if( !str_cmp( word, "End" ) )
          {
             if( !room )
             {
                bug( "Home %d has dumped objects in limbo.", home->idnum );
                room = get_room_index( ROOM_VNUM_LIMBO );
             }
             rset_supermob( room );
             /* Clear the room */
             for ( obj = room->first_content; obj; obj = obj_next )
             {
                obj_next = obj->next_content;
                extract_obj( obj );
             }
             /* Dump the loot */
             for ( obj = supermob->first_carrying; obj; obj = obj_next )
             {
                obj_next = obj->next_content;
                obj_from_char( obj );
                obj_to_room( obj, room );
             }
             release_supermob();                 
             return;
           }
           break;
      case 'V':
          if( !str_cmp( word, "Vnum" ) ) 
          {
             fMatch = TRUE;
             room = get_room_index( fread_number(fp ) );
          }
          break;
      }
      if( !fMatch )
         bug( "fread_home unmatched string %s", word );
      
   }
}

void buy_home( CHAR_DATA *ch, HOME_DATA *home, char *title )
{
  int x;
  ROOM_INDEX_DATA *room;
  AREA_DATA *tArea;

  tArea = NULL;

  if( home->player )
     DISPOSE( home->player );
  if( home->account )
     DISPOSE( home->account );

   home->player = str_dup( ch->name );
   if( ch->desc->account )
      home->account = str_dup( ch->desc->account->name );
   else
      home->account = str_dup("");

   for( x = home->firstroom; x <= home->lastroom; x++ )
   {
      room = get_room_index( x );
      if( room )
      {
         if( tArea != room->area )
         {
            if( tArea == NULL )    
                tArea = room->area;
             else
             {
                fold_area( tArea, tArea->filename, FALSE );
                tArea = room->area;
             }  
          }
          REMOVE_BIT( room->room_flags, ROOM_EMPTY_HOME );
          SET_BIT( room->room_flags, ROOM_PLR_HOME );  
          STRFREE( room->name );
          room->name = STRALLOC( title );
      }
   }
   if( tArea )
      fold_area( tArea, tArea->filename, FALSE );
   save_home_data( home );
   return;
}

void sell_home( HOME_DATA *home )
{
   int x;
   ROOM_INDEX_DATA *room;
   AREA_DATA *tArea;
   tArea = NULL;

   DISPOSE( home->player );
   DISPOSE( home->account );
   home->player = str_dup( "" );
   home->account = str_dup( "" );
   for( x = home->firstroom; x <= home->lastroom; x++ )
   {
      room = get_room_index( x );
      if( room )
      {  
         if( tArea != room->area ) 
         {   
           /* Hopefully this won't actually be an issue... 
            * -Lajos 
            */
             if( tArea == NULL )    
                tArea = room->area;
             else
             {
                fold_area( tArea, tArea->filename, FALSE );
                tArea = room->area;
             }
         }
         REMOVE_BIT( room->room_flags, ROOM_PLR_HOME );
         SET_BIT( room->room_flags, ROOM_EMPTY_HOME );  
         STRFREE( room->name );
         room->name = STRALLOC( "An Empty Apartment" );
      }
   }
   if( tArea )
      fold_area( tArea, tArea->filename, FALSE );
   save_home_data( home );
   return;
}

/* Initialize all homes based on one room homes. Should only be used once.
 * -Lajos
 */
void do_initialize_homes( CHAR_DATA *ch, char *argument ) 
{
    int iHash = 0;
    ROOM_INDEX_DATA *pRoomIndex;
    char buf[MAX_STRING_LENGTH];
    int home_id = 0;
    HOME_DATA *home;

    first_home = NULL;
    last_home  = NULL;
   
    for ( iHash = 0; iHash < MAX_KEY_HASH; iHash++ )
    {
        for ( pRoomIndex  = room_index_hash[iHash];
              pRoomIndex;
              pRoomIndex  = pRoomIndex->next )
        {
           home = NULL;
           if( IS_SET( pRoomIndex->room_flags, ROOM_PLR_HOME ) )
           {
              sprintf( buf, "Home in room %d reset.", pRoomIndex->vnum );
              log_string( buf );
              REMOVE_BIT(pRoomIndex->room_flags, ROOM_PLR_HOME);
              SET_BIT(pRoomIndex->room_flags, ROOM_EMPTY_HOME);
              STRFREE( pRoomIndex->name );
              pRoomIndex->name = STRALLOC( "Empty Home" );
           }
           if( IS_SET( pRoomIndex->room_flags, ROOM_EMPTY_HOME ) )
           {
              CREATE( home, HOME_DATA, 1 );
              home->idnum = home_id++;
              LINK( home, first_home, last_home, next, prev );
              home->account = str_dup( "" );
              home->player  = str_dup( "" );
              home->firstroom = pRoomIndex->vnum;
              home->lastroom  = pRoomIndex->vnum;
           }
              
        }
    }
    do_foldarea( ch, "all" );
    send_to_char( "Done.\n\r", ch );
    save_all_homes();
    return;
}

void do_homes( CHAR_DATA *ch, char *argument )
{
   int sn;
   bool list = TRUE;
   char arg1[MAX_INPUT_LENGTH];
   HOME_DATA *home;

   argument = one_argument( argument, arg1 );
   if( arg1 && arg1[0] != '\0' )
   {
      if( is_number( arg1 ) )
      {
         if( ( home = get_home_by_idnum( atoi(arg1) )) != NULL )
             list = FALSE;
         else if( (home = get_home_by_vnum( atoi(arg1) )) != NULL );
             list = FALSE;
      }
      else if( (home = get_home_by_name( arg1 )) != NULL)
         list = FALSE;
      if( !home )
         list = TRUE;
   }

   if( list )
   {
      for( home = first_home; home; home = home->next )
         ch_printf( ch, "&w&zID&w:&B %3d &w&zLow Vnum&w:&B %10d &w&zHigh Vnum&w:&B %10d\n\r", home->idnum, home->firstroom, home->lastroom ); 
   }
   else
   {
      ch_printf( ch, "&w&zID&w:&B %3d &w&zLow Vnum&w:&B %10d &w&zHigh Vnum&w:&B %10d\n\r", home->idnum, home->firstroom, home->lastroom );
      ch_printf( ch, "&w&zAccount&w:&B %30s &w&zPlayer&w:&B %30s", home->account, home->player );
   }
   return;
}

void load_races( )
{
   char filename[256];
   FILE *fp;
   RACE_DATA *race;

   top_race = 0;

   sprintf( filename, "%sraces.dat", SYSTEM_DIR );
   if ( ( fp = fopen( filename, "r" ) ) != NULL )
   {
      for ( ; ; )
      {
         char letter;
         char *word;
         letter = fread_letter( fp );
         if ( letter == '*' )
         {
             fread_to_eol( fp );
             continue;
         }
         if ( letter != '#' )
         {
             bug( "Load_races: # not found.", 0 );
             break;
         }
         word = fread_word( fp );
         if ( !str_cmp( word, "RACE" ) )
         {
            CREATE( race, RACE_DATA, 1 );
            fread_race( race, fp );
            race_table[top_race] = race;
            top_race++;
            continue;
         }
         else if ( !str_cmp( word, "END"  ) )
            break;
         else
         {
            char buf[MAX_STRING_LENGTH];
            sprintf( buf, "Load_races: bad section: %s.", word );
            bug( buf, 0 );
            continue;
         }
      }
      fclose( fp );
   }
   else
   {
      char buf[MAX_STRING_LENGTH];
      sprintf(buf, "load_races: could not open races file.");
      bug( buf, 0 );
   }
   return;
}

void save_races( )
{
   FILE *fp;
   char filename[256];
   int sn, x;
   sh_int loop;

   sprintf( filename, "%sraces.dat", SYSTEM_DIR );
   if( ( fp = fopen( filename, "w" )) == NULL )
   {
      bug( "Failure to save races." );
      return;
   }
   else
   {
      for( sn = 0; sn < top_race; sn++ )
      {
         fprintf( fp, "#RACE\n" );
         fprintf( fp, "Name            %s~\n", race_table[sn]->name );
         fprintf( fp, "AttBonus      " );
         for(loop = 0; loop < MAX_ATTRIBUTE; loop++)
            fprintf(fp, "%d ", race_table[sn]->att_bonuses[loop]);
         fprintf( fp, "\n" );
         for( loop = 0; loop < race_table[sn]->top_eye_color; loop++ )
            fprintf(fp, "EyeColor %d %d %s~\n",  race_table[sn]->eye_color[loop]->mutation, 
                                                 race_table[sn]->eye_color[loop]->genders, 
                                                 race_table[sn]->eye_color[loop]->description );
         for( loop = 0; loop < race_table[sn]->top_hair_color; loop++ )
            fprintf(fp, "HairColor %d %d %s~\n",  race_table[sn]->hair_color[loop]->mutation,
                                                  race_table[sn]->hair_color[loop]->genders,
                                                  race_table[sn]->hair_color[loop]->description );
         for( loop = 0; loop < race_table[sn]->top_skin_tone; loop++ )
            fprintf(fp, "SkinTone %d %d %s~\n",  race_table[sn]->skin_tone[loop]->mutation,
                                                 race_table[sn]->skin_tone[loop]->genders,
                                                 race_table[sn]->skin_tone[loop]->description );
         for( loop = 0; loop < race_table[sn]->top_skin_type; loop++ )
            fprintf(fp, "SkinType %d %d %s~\n",  race_table[sn]->skin_type[loop]->mutation,
                                                 race_table[sn]->skin_type[loop]->genders,
                                                 race_table[sn]->skin_type[loop]->description );
         for( loop = 0; loop < race_table[sn]->top_nose; loop++ )
            fprintf(fp, "Nose %d %d %s~\n",      race_table[sn]->noses[loop]->mutation,
                                                 race_table[sn]->noses[loop]->genders,
                                                 race_table[sn]->noses[loop]->description );
         for( loop = 0; loop < race_table[sn]->top_ears; loop++ )
            fprintf(fp, "Ears %d %d %s~\n",      race_table[sn]->ears[loop]->mutation,
                                                 race_table[sn]->ears[loop]->genders,
                                                 race_table[sn]->ears[loop]->description );
         for( loop = 0; loop < race_table[sn]->top_lips; loop++ )
            fprintf(fp, "Lips %d %d %s~\n",      race_table[sn]->lips[loop]->mutation,
                                                 race_table[sn]->lips[loop]->genders,
                                                 race_table[sn]->lips[loop]->description );

         for( loop = 0; loop < race_table[sn]->top_appendage; loop++ )
            fprintf(fp, "Appendage %d %d %s~\n", race_table[sn]->appendage[loop]->location, 
                                                 race_table[sn]->appendage[loop]->genders,
                                                 race_table[sn]->appendage[loop]->description );
         fprintf( fp, "Genders         %d\n", race_table[sn]->genders);
         fprintf( fp, "Language        %d\n", race_table[sn]->language);
         fprintf( fp, "Wearlocs        %d\n", race_table[sn]->wearlocs );
         fprintf( fp, "LowHeight       %d\n", race_table[sn]->low_height );
         fprintf( fp, "HighHeight      %d\n", race_table[sn]->high_height );
         fprintf( fp, "Resist          %d\n", race_table[sn]->resist );
         fprintf( fp, "Suscept         %d\n", race_table[sn]->suscept );
         fprintf( fp, "Immune          %d\n", race_table[sn]->immune );
         fprintf( fp, "Affected        %d\n", race_table[sn]->affected );
         fprintf( fp, "Flags           %d\n", race_table[sn]->flags );
         fprintf( fp, "Eyes            %d\n", race_table[sn]->eyes );
         fprintf( fp, "NumEars            %d\n", race_table[sn]->numears );
         fprintf( fp, "Fingers         %d\n", race_table[sn]->fingers );
         fprintf( fp, "Toes            %d\n", race_table[sn]->toes );
         fprintf( fp, "Mouths          %d\n", race_table[sn]->mouths );
         fprintf( fp, "NumNoses           %d\n", race_table[sn]->numnoses );
         fprintf( fp, "FacialHair      %d\n", race_table[sn]->facial_hair );
         fprintf( fp, "End\n\n" );
      }
      fprintf( fp, "#END\n" );
   }
   fclose( fp );
}


void fread_race( RACE_DATA *race, FILE *fp )
{
     char buf[MAX_STRING_LENGTH];
     char *word;
     char *line;
     sh_int x;
     int  sn;

     bool fMatch;

     if(top_race >= MAX_RACE)
     {
        bug("Races have overgone their maximum.", 0);
     }

     race->top_skin_type  = 0;
     race->top_skin_tone  = 0;
     race->top_eye_color  = 0;
     race->top_hair_color = 0;
     race->top_appendage  = 0;
     race->top_ears       = 0;
     race->top_nose       = 0;
     race->top_lips       = 0;
     race->eyes     = 2;
     race->toes     = 5;
     race->fingers  = 5;
     race->numnoses    = 1;
     race->mouths   = 1;
     race->numears     = 2;

     for ( ; ; )
     {
        word   = feof( fp ) ? "End" : fread_word( fp );
        fMatch = FALSE;
        
        switch ( UPPER(word[0]) )
        {
        case '*':
            fMatch = TRUE;
            fread_to_eol( fp );
            break;
        case 'A':
            if ( !str_cmp( word, "AttBonus"  ) )
            {
                line = fread_line( fp );
                char statistic[MAX_STRING_LENGTH];
                x = 0;
                while( line[0] != '\0' )
                {
                   if(x >= MAX_ATTRIBUTE)
                      break;
                   line = one_argument(line, statistic);
                   race->att_bonuses[x] = atoi(statistic);
                   x++;
                }
                fMatch = TRUE;
                break;
            }
            if( !str_cmp( word, "Appendage" ) )
            {
               fMatch = TRUE;
               if( race->top_appendage >= MAX_APPENDAGE )
               {
                  fread_to_eol( fp );
                  break;
               }
               CREATE( race->appendage[race->top_appendage], APPENDAGE_DATA, 1 );
               race->appendage[race->top_appendage]->location    = fread_number( fp );
               race->appendage[race->top_appendage]->genders     = fread_number( fp );
               race->appendage[race->top_appendage]->description = fread_string( fp );
               race->top_appendage++;
            }
            KEY( "Affected", race->affected, fread_number(fp) );
            break;
        case 'E':
            if ( !str_cmp( word, "End" ) )
            {
               race->sn = top_race;
               fMatch = TRUE;
               return;
            }
            if( !str_cmp( word, "Ears" ) )
            {
               fMatch = TRUE;
               if( race->top_eye_color >= MAX_EARS )
               {
                  fread_to_eol( fp );
                  break;
               }
               CREATE( race->ears[race->top_ears], DOSSIER_DATA, 1 );
               race->ears[race->top_ears]->mutation    = fread_number( fp );
               race->ears[race->top_ears]->genders     = fread_number( fp );
               race->ears[race->top_ears]->description = fread_string( fp );
               race->top_ears++;
               break;
            }
            if( !str_cmp( word, "EyeColor" ) )
            {
               fMatch = TRUE;
               if( race->top_eye_color >= MAX_EYE_COLOR )
               {
                  fread_to_eol( fp );
                  break;
               }
               CREATE( race->eye_color[race->top_eye_color], DOSSIER_DATA, 1 );
               race->eye_color[race->top_eye_color]->mutation    = fread_number( fp );
               race->eye_color[race->top_eye_color]->genders     = fread_number( fp );
               race->eye_color[race->top_eye_color]->description = fread_string( fp );
               race->top_eye_color++;
               break;
            }
            KEY( "Eyes", race->eyes, fread_number( fp ) );
            break;
        case 'F':
            KEY( "FacialHair", race->facial_hair, fread_number( fp ) );
            KEY( "Fingers", race->fingers, fread_number( fp ) );
            KEY( "Flags", race->flags, fread_number( fp ) );
            break;
        case 'G':
            KEY( "Genders", race->genders, fread_number(fp) );
            break;
        case 'H':
            KEY( "HighHeight", race->high_height, fread_number( fp ) );
            if( !str_cmp( word, "HairColor" ) )
            {
               fMatch = TRUE;
               if( race->top_hair_color >= MAX_HAIR_COLOR )
               {
                  fread_to_eol( fp );
                  break;
               }
               CREATE( race->hair_color[race->top_hair_color], DOSSIER_DATA, 1 );
               race->hair_color[race->top_hair_color]->mutation    = fread_number( fp );
               race->hair_color[race->top_hair_color]->genders     = fread_number( fp );
               race->hair_color[race->top_hair_color]->description = fread_string( fp );
               race->top_hair_color++;
               break;
            }
            break;
        case 'I':
            KEY( "Immune", race->immune, fread_number( fp ) );
            break;
        case 'L':
            KEY( "Language", race->language, fread_number(fp) );
            KEY( "LowHeight", race->low_height, fread_number( fp ) );
            if( !str_cmp( word, "Lips" ) )
            {
               fMatch = TRUE;
               if( race->top_lips >= MAX_LIPS )
               {
                  fread_to_eol( fp );
                  break;
               }
               CREATE( race->lips[race->top_lips], DOSSIER_DATA, 1 );
               race->lips[race->top_lips]->mutation    = fread_number( fp );
               race->lips[race->top_lips]->genders     = fread_number( fp );
               race->lips[race->top_lips]->description = fread_string( fp );
               race->top_lips++;
               break;
            }

            break;
        case 'M':
            KEY( "Mouths", race->mouths, fread_number( fp ) );
            break;
        case 'N':
            KEY( "Name", race->name, fread_string(fp) );
            KEY( "NumEars", race->numears, fread_number( fp ) );
            KEY( "NumNoses", race->numnoses, fread_number( fp ) );
            if( !str_cmp( word, "Nose" ) )
            {
               fMatch = TRUE;
               if( race->top_nose >= MAX_NOSES )
               {
                  fread_to_eol( fp );
                  break;
               }
               CREATE( race->noses[race->top_nose], DOSSIER_DATA, 1 );
               race->noses[race->top_nose]->mutation    = fread_number( fp );
               race->noses[race->top_nose]->genders     = fread_number( fp );
               race->noses[race->top_nose]->description = fread_string( fp );
               race->top_nose++;
               break;
            }

            break;
        case 'R':
            KEY( "Resist", race->resist, fread_number( fp ) );
            break;
        case 'S':
            if( !str_cmp( word, "SkinTone" ) )
            {
               fMatch = TRUE;
               if( race->top_skin_tone >= MAX_SKIN_TONE )
               {
                  fread_to_eol( fp );
                  break;
               }
               CREATE( race->skin_tone[race->top_skin_tone], DOSSIER_DATA, 1 );
               race->skin_tone[race->top_skin_tone]->mutation    = fread_number( fp );
               race->skin_tone[race->top_skin_tone]->genders     = fread_number( fp );
               race->skin_tone[race->top_skin_tone]->description = fread_string( fp );
               race->top_skin_tone++;
            }
            if( !str_cmp( word, "SkinType" ) )
            {
               fMatch = TRUE;
               if( race->top_skin_type >= MAX_SKIN_TYPE )
               {
                  fread_to_eol( fp );
                  break;
               }
               CREATE( race->skin_type[race->top_skin_type], DOSSIER_DATA, 1 );
               race->skin_type[race->top_skin_type]->mutation    = fread_number( fp );
               race->skin_type[race->top_skin_type]->genders     = fread_number( fp );
               race->skin_type[race->top_skin_type]->description = fread_string( fp );
               race->top_skin_type++;
            }
            KEY( "Suscept", race->suscept, fread_number( fp ) );
            break;
        case 'T':
            KEY( "Toes", race->toes, fread_number( fp ) );
            break;
        case 'W':
            KEY( "Wearlocs", race->wearlocs, fread_number( fp ) );
            break;
        }
        if ( !fMatch )
        {
            sprintf( buf, "Fread_race: no match: %s", word );
            bug( buf, 0 );
        }
    }
}

void do_races( CHAR_DATA *ch, char *argument )
{
   sh_int race_index;
   sh_int misc_index;
   sh_int spacer; 
   sh_int iLang;
   int sn;
   bool list = TRUE;
   RACE_DATA *race;
   char arg1[MAX_INPUT_LENGTH];

   argument = one_argument( argument, arg1 );
   if( arg1 && arg1[0] != '\0' )
   {
      if( is_number( arg1 ) )
      {
         if( (race = get_race_by_sn( atoi(arg1) )) != NULL );
             list = FALSE;
      }
      else if( (race = get_race_by_name( arg1 )) != NULL)
         list = FALSE;
      if( !race )
         list = TRUE;
   }
   if( list )
   {
      for( sn = 0; sn < top_race; sn++)
      {
        ch_printf(ch, "&w&zSN&w: &B%2d &w&zName&w: &B%s\n\r", race_table[sn]->sn, race_table[sn]->name );
      }
      return;
   }
   else
   {
      pager_printf( ch, "&w&zName&w: &B%-20s &w&zIndex&w:&B %d\n\r", race->name, race->sn );
 
      pager_printf( ch, "&w&zGender Availability&w: &B%s\n\r", flag_genders( race->genders ) );
      pager_printf( ch, "&w&zFacial Hair&w:&B %-20s\n\r", flag_genders( race->facial_hair ) );
      pager_printf( ch, "&w&zEyes&w:  &B %3d    &w&zEars&w:&B %3d &w&zNoses&w:&B %3d\n\r", race->eyes, race->numears, race->numnoses ); 
      pager_printf( ch, "&w&zMouths&w:&B %3d &w&zFingers&w:&B %3d  &w&zToes&w:&B %3d\n\r", race->mouths, race->fingers, race->toes );
      pager_printf( ch, "&w&zFlags&w:&B %s\n\r", flag_string( race->flags, race_flags ) );
      pager_printf( ch, "&w&zHeight Range&w:&B %d-%d cm\n\r", race->low_height, race->high_height );
      pager_printf( ch, "&w&zResistance&w:&B %s\n\r", flag_string( race->resist, ris_flags ) );
      pager_printf( ch, "&w&zSuscept&w:&B %s\n\r", flag_string( race->suscept, ris_flags ) );
      pager_printf( ch, "&w&zImmune&w:&B %s\n\r", flag_string( race->immune, ris_flags ) );
      pager_printf( ch, "&w&zAffected&w:&B %s\n\r", flag_string( race->affected, a_flags ) );
      pager_printf( ch, "&w&zRestricted Wearlocs&w:&B %s\n\r", flag_string( race->wearlocs, w_flags  ) );
      pager_printf( ch, "&w&zLanguages:&w:&B" );
      for( iLang = 0; lang_array[iLang] != LANG_UNKNOWN; iLang++ )
      {
         if( IS_SET( race->language, lang_array[iLang] ) ) /* A Hit */
             pager_printf( ch, "%s ", lang_names[iLang] ); /* The variable with the languages name */
      }
      pager_printf( ch, "\n\r");
      pager_printf( ch, "\n\r&w&zRacial Adjustments:\n\r");
      pager_printf( ch, "&w&zAttributes:\n\r" );
      for( misc_index = 0; misc_index < MAX_ATTRIBUTE; misc_index++ )
      {
         pager_printf( ch, "&w&z%3s&w:&B %3d ", attribute_abbrev[misc_index], 
                       race->att_bonuses[misc_index] );
      }
      pager_printf( ch, "\n\r&w&zSkin Types&w:\n\r" );
      for( misc_index = 0; misc_index < race->top_skin_type; misc_index++ )
      {
         pager_printf( ch, "&w&zID&w: &B%3d &w&zMutation: &B%3s &w&zGenders&w: &B%-20s &w&zDesc&w:&B %s\n\r", misc_index,
                       race->skin_type[misc_index]->mutation ? "Yes" : "No",
                       flag_genders( race->skin_type[misc_index]->genders ), 
                       race->skin_type[misc_index]->description );
      }
      pager_printf( ch, "&w&zSkin Tones&w:\n\r" );
      for( misc_index = 0; misc_index < race->top_skin_tone; misc_index++ )
      {
         pager_printf( ch, "&w&zID&w: &B%3d &w&zMutation: &B%3s &w&zGenders&w: &B%-20s &w&zDesc&w:&B %s\n\r", misc_index,
                       race->skin_tone[misc_index]->mutation ? "Yes" : "No",
                       flag_genders( race->skin_tone[misc_index]->genders ),
                       race->skin_tone[misc_index]->description );
      }
      pager_printf( ch, "&w&zHair Colors&w:\n\r" );
      for( misc_index = 0; misc_index < race->top_hair_color; misc_index++ )
      {
         pager_printf( ch, "&w&zID&w: &B%3d &w&zMutation: &B%3s &w&zGenders&w: &B%-20s &w&zDesc&w:&B %s\n\r", misc_index,
                       race->hair_color[misc_index]->mutation ? "Yes" : "No",
                       flag_genders( race->hair_color[misc_index]->genders ),
                       race->hair_color[misc_index]->description );
      }
      pager_printf( ch, "&w&zEye Colors&w:\n\r" );
      for( misc_index = 0; misc_index < race->top_eye_color; misc_index++ )
      {
         pager_printf( ch, "&w&zID&w: &B%3d &w&zMutation: &B%3s &w&zGenders&w: &B%-20s &w&zDesc&w:&B %s\n\r", misc_index,
                       race->eye_color[misc_index]->mutation ? "Yes" : "No",
                       flag_genders( race->eye_color[misc_index]->genders ),
                       race->eye_color[misc_index]->description );
      }
      pager_printf( ch, "&w&zEars&w:\n\r" );
      for( misc_index = 0; misc_index < race->top_ears; misc_index++ )
      {
         pager_printf( ch, "&w&zID&w: &B%3d &w&zMutation: &B%3s &w&zGenders&w: &B%-20s &w&zDesc&w:&B %s\n\r", misc_index,
                       race->ears[misc_index]->mutation ? "Yes" : "No",
                       flag_genders( race->ears[misc_index]->genders ),
                       race->ears[misc_index]->description );
      }
      pager_printf( ch, "&w&zNoses:\n\r" );
      for( misc_index = 0; misc_index < race->top_nose; misc_index++ )
      {
         pager_printf( ch, "&w&zID&w: &B%3d &w&zMutation: &B%3s &w&zGenders&w: &B%-20s &w&zDesc&w:&B %s\n\r", misc_index,
                       race->noses[misc_index]->mutation ? "Yes" : "No",
                       flag_genders( race->noses[misc_index]->genders ),
                       race->noses[misc_index]->description );
      }
      pager_printf( ch, "&w&zLips:\n\r" );
      for( misc_index = 0; misc_index < race->top_lips; misc_index++ )
      {
         pager_printf( ch, "&w&zID&w: &B%3d &w&zMutation: &B%3s &w&zGenders&w: &B%-20s &w&zDesc&w:&B %s\n\r", misc_index,
                       race->lips[misc_index]->mutation ? "Yes" : "No",
                       flag_genders( race->lips[misc_index]->genders ),
                       race->lips[misc_index]->description );
      }

      pager_printf( ch, "&w&zAppendages&w:\n\r" );
      for( misc_index = 0; misc_index < race->top_appendage; misc_index++ )
      {
         pager_printf( ch, "&w&zID&w: &B%3d &w&zLocation&w: &B%-15s &w&zGenders&w;&B %-20s &w&zDescription&w:&B %s\n\r", misc_index,  
                           flag_string( race->appendage[misc_index]->location, w_flags ),
                           flag_genders( race->appendage[misc_index]->genders ),
                           race->appendage[misc_index]->description ); 
      }
      pager_printf( ch, "\n\r");
   }
}

/* Adjust race attributes.
 * -Lajos
 */
void do_setrace(CHAR_DATA *ch, char *argument)
{
   char arg1[MAX_INPUT_LENGTH];
   char arg2[MAX_INPUT_LENGTH];
   char arg3[MAX_INPUT_LENGTH];
   char arg4[MAX_INPUT_LENGTH];

   int sn;
   int value;
   int value2;
   int language;

   RACE_DATA *race;

   if(!str_cmp(argument, "save") )
   {
      send_to_char("Done.\n\r", ch);
      save_races();
      return;
   }
   argument = one_argument(argument, arg1);
   argument = one_argument(argument, arg2);

   if(argument[0] == '\0')
   {
      send_to_char("Syntax: setrace <type> <field> <value>\n\r", ch);
      send_to_char("Syntax: setrace <type> create <newfield>\n\r", ch );
      send_to_char("Expandable fields are:\n\r", ch );
      send_to_char("  hair_color, eye_color, skin_tone, skin_type, appendage\n\r", ch );
      send_to_char("  nose, lips, ears\n\r", ch );
      send_to_char("Fields are:\n\r", ch);
      send_to_char(" name, hair_color, eye_color, skin_tone, skin_type\n\r", ch );
      send_to_char(" low_height, high_height, genders, appendage\n\r", ch );
      send_to_char(" language, resist, suscept, immune, affected, flags\n\r", ch );
      send_to_char(" str, dex, con, int, wis, cha, lck, frc\n\r", ch );
      send_to_char(" eyes, numears, mouths, numnoses, fingers, toes, facial_hair\n\r", ch );
      send_to_char(" nose, lips, ears\n\r", ch );
      send_to_char("Subfields of hair_color, etc are:\n\r", ch );
      send_to_char(" mutation, description, genders\n\r", ch );
      send_to_char("Subfields of appendage are:\n\r", ch );
      send_to_char(" location, description, genders\n\r", ch );
      return;
   }
   if((sn = get_race_sn(arg1)) == -1)
   {
      if( is_number( arg1 ) )
      {
         sn = atoi(arg1);
         if(sn < 0 || sn > top_race)
         {
            send_to_char("Invalid race.\n\r", ch);
            return;
         } 
      }
   }
   if(!str_cmp(arg2, "create" ) )
   {
      if( !str_cmp(argument, "ears" ) )
      {
         if( race_table[sn]->top_ears >= MAX_EARS )
         {
             send_to_char( "Already have too many ears, update max in mud.h\n\r", ch );
             return;
         }
         value = race_table[sn]->top_ears;
         CREATE( race_table[sn]->ears[value], DOSSIER_DATA, 1 );
         race_table[sn]->ears[value]->mutation = 0;
         race_table[sn]->ears[value]->description = STRALLOC( "Default" );
         race_table[sn]->top_ears++;
         send_to_char( "Done.\n\r", ch );
         return;
      }
      if( !str_cmp(argument, "skin_tone" ) )
      {
         if( race_table[sn]->top_skin_tone >= MAX_SKIN_TONE )
         {
             send_to_char( "Already have too many skin tones, update max in mud.h\n\r", ch );
             return;
         }
         value = race_table[sn]->top_skin_tone;
         CREATE( race_table[sn]->skin_tone[value], DOSSIER_DATA, 1 );
         race_table[sn]->skin_tone[value]->mutation = 0;
         race_table[sn]->skin_tone[value]->description = STRALLOC( "Default" );
         race_table[sn]->top_skin_tone++;
         send_to_char( "Done.\n\r", ch );
         return;
      }
      if( !str_cmp(argument, "skin_type" ))
      {
         if( race_table[sn]->top_skin_type >= MAX_SKIN_TYPE )
         {
             send_to_char( "Already have too many skin types, update max in mud.h\n\r", ch );
             return;
         }
         value = race_table[sn]->top_skin_type;
         CREATE( race_table[sn]->skin_type[value], DOSSIER_DATA, 1 );
         race_table[sn]->skin_type[value]->mutation = 0;
         race_table[sn]->skin_type[value]->description = STRALLOC( "Default" );
         race_table[sn]->top_skin_type++;
         send_to_char( "Done.\n\r", ch );
         return; 
      }
      if( !str_cmp(argument, "hair_color" ))
      {
         if( race_table[sn]->top_hair_color >= MAX_HAIR_COLOR )
         {
             send_to_char( "Already have too many hair types, update max in mud.h\n\r", ch );
             return;
         }
         value = race_table[sn]->top_hair_color;
         CREATE( race_table[sn]->hair_color[value], DOSSIER_DATA, 1 );
         race_table[sn]->hair_color[value]->mutation = 0;
         race_table[sn]->hair_color[value]->description = STRALLOC( "Default" );
         race_table[sn]->top_hair_color++;
         send_to_char( "Done.\n\r", ch );
         return;
      }
      if( !str_cmp(argument, "eye_color" ))
      {
         if( race_table[sn]->top_eye_color >= MAX_EYE_COLOR )
         {
             send_to_char( "Already have too many eye colors, update max in mud.h\n\r", ch );
             return;
         }
         value = race_table[sn]->top_eye_color;
         CREATE( race_table[sn]->eye_color[value], DOSSIER_DATA, 1 );
         race_table[sn]->eye_color[value]->mutation = 0;
         race_table[sn]->eye_color[value]->description = STRALLOC( "Default" );
         race_table[sn]->top_eye_color++;
         send_to_char( "Done.\n\r", ch );
         return;
      }
      if( !str_cmp(argument, "appendage" ) )
      {
         if( race_table[sn]->top_appendage >= MAX_APPENDAGE )
         {
             send_to_char( "Already have too many appendages, update max in mud.h\n\r", ch );
             return;
         }
         value = race_table[sn]->top_appendage;
         CREATE( race_table[sn]->appendage[value], APPENDAGE_DATA, 1 );
         race_table[sn]->appendage[value]->genders = 0;
         race_table[sn]->appendage[value]->location = 0;
         race_table[sn]->appendage[value]->description = STRALLOC( "Default" );
         race_table[sn]->top_appendage++;
         send_to_char( "Done.\n\r", ch );
         return;
      }
      if( !str_cmp(argument, "lips" ) )
      {
         if( race_table[sn]->top_lips >= MAX_LIPS )
         {
             send_to_char( "Already have too many lips, update max in mud.h\n\r", ch );
             return;
         }
         value = race_table[sn]->top_lips;
         CREATE( race_table[sn]->lips[value], DOSSIER_DATA, 1 );
         race_table[sn]->lips[value]->mutation = 0;
         race_table[sn]->lips[value]->description = STRALLOC( "Default" );
         race_table[sn]->top_lips++;
         send_to_char( "Done.\n\r", ch );
         return;
      }
      if( !str_cmp(argument, "nose" ) )
      {
         if( race_table[sn]->top_nose >= MAX_NOSES )
         {
             send_to_char( "Already have too many noses, update max in mud.h\n\r", ch );
             return;
         }
         value = race_table[sn]->top_nose;
         CREATE( race_table[sn]->noses[value], DOSSIER_DATA, 1 );
         race_table[sn]->noses[value]->mutation = 0;
         race_table[sn]->noses[value]->description = STRALLOC( "Default" );
         race_table[sn]->top_nose++;
         send_to_char( "Done.\n\r", ch );
         return;
      }
      send_to_char( "Create what?\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "name"))
   {
      if((race = get_race_by_name(argument)) != NULL)
      {
         send_to_char("Race name already in use.\n\r", ch);
         return;
      }
      STRFREE(race_table[sn]->name);
      race_table[sn]->name = STRALLOC(argument);
      send_to_char("Done.\n\r", ch);
      return;
   }
   if( !str_cmp( arg2, "language" ) )
   {
      value = get_langflag( argument );
      if( value == LANG_UNKNOWN )
      {
         send_to_char( "Unknown language.\n\r", ch );
         return;
      }
      TOGGLE_BIT( race_table[sn]->language, value );
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp( arg2, "genders" ) )
   {
      if ( !argument || argument[0] == '\0' )
      {
         send_to_char( "Usage: setrace <type> gender <flag> [flag]...\n\r", ch );
         return;
      }
      while ( argument[0] != '\0' )
      {
         argument = one_argument( argument, arg3 );
         value = get_gender( arg3 );
         if ( value == -1  )
              ch_printf( ch, "Unknown flag: %s\n\r", arg3 );
         else
              TOGGLE_BIT( race_table[sn]->genders, value);
      }
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp( arg2, "facial_hair" ) )
   {
      if ( !argument || argument[0] == '\0' )
      {
         send_to_char( "Usage: setrace <type> facial_hair <flag> [flag]...\n\r", ch );
         return;
      }
      while ( argument[0] != '\0' )
      {
         argument = one_argument( argument, arg3 );
         value = get_gender( arg3 );
         if ( value == -1  )
              ch_printf( ch, "Unknown flag: %s\n\r", arg3 );
         else
              TOGGLE_BIT( race_table[sn]->facial_hair, value);
      }
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp( arg2, "resist" ) )
   {
      if ( !argument || argument[0] == '\0' )
      {
         send_to_char( "Usage: setrace <type> resist <flag> [flag]...\n\r", ch );
         return;
      }
      while ( argument[0] != '\0' )
      {
         argument = one_argument( argument, arg3 );
         value = get_risflag( arg3 );
         if ( value < 0 || value > 31 )
              ch_printf( ch, "Unknown flag: %s\n\r", arg3 );
         else
              TOGGLE_BIT( race_table[sn]->resist, 1 << value );
      }
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp( arg2, "suscept" ) )
   {
      if ( !argument || argument[0] == '\0' )
      {
         send_to_char( "Usage: setrace <type> suscept <flag> [flag]...\n\r", ch );
         return;
      }
      while ( argument[0] != '\0' )
      {
         argument = one_argument( argument, arg3 );
         value = get_risflag( arg3 );
         if ( value < 0 || value > 31 )
              ch_printf( ch, "Unknown flag: %s\n\r", arg3 );
         else
              TOGGLE_BIT( race_table[sn]->suscept, 1 << value );
      }
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp( arg2, "immune" ) )
   {
      if ( !argument || argument[0] == '\0' )
      {
         send_to_char( "Usage: setrace <type> immune <flag> [flag]...\n\r", ch );
         return;
      }
      while ( argument[0] != '\0' )
      {
         argument = one_argument( argument, arg3 );
         value = get_risflag( arg3 );
         if ( value < 0 || value > 31 )
              ch_printf( ch, "Unknown flag: %s\n\r", arg3 );
         else
              TOGGLE_BIT( race_table[sn]->immune, 1 << value );
      }
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp( arg2, "affected" ) )
   {
        if ( !argument || argument[0] == '\0' )
        {
           send_to_char( "Usage: setrace <type> affected <flag> [flag]...\n\r", ch);
           do_affectedtypes( ch, "");
           return;
        }
        while ( argument[0] != '\0' )
        {
           argument = one_argument( argument, arg3 );
           value = get_aflag( arg3 );
           if ( value < 0 || value > 31 )
             ch_printf( ch, "Unknown flag: %s\n\r", arg3 );
           else
             TOGGLE_BIT( race_table[sn]->affected, 1 << value );
        }
        send_to_char( "Done.\n\r", ch );
        return;
   }
   if( !str_cmp( arg2, "wearlocs" ) )
   {
        if ( !argument || argument[0] == '\0' )
        {
           send_to_char( "Usage: setrace <type> wearlocs <flag> [flag]...\n\r", ch);
           return;
        }
        while ( argument[0] != '\0' )
        {
           argument = one_argument( argument, arg3 );
           value = get_wflag( arg3 );
           if ( value < 0 || value > 31 )
             ch_printf( ch, "Unknown flag: %s\n\r", arg3 );
           else
             TOGGLE_BIT( race_table[sn]->wearlocs, 1 << value );
        }
        send_to_char( "Done.\n\r", ch );
        return;
   }
   if( !str_cmp( arg2, "flags" ) )
   {
      if ( !argument || argument[0] == '\0' )
      {
         send_to_char( "Usage: setrace <type> flags <flag> [flag]...\n\r", ch );
         return;
      }
      while ( argument[0] != '\0' )
      {
         argument = one_argument( argument, arg3 );
         value = get_raceflag( arg3 );
         if ( value < 0 || value > 31 )
              ch_printf( ch, "Unknown flag: %s\n\r", arg3 );
         else
              TOGGLE_BIT( race_table[sn]->flags, 1 << value );
      }
      send_to_char( "Done.\n\r", ch );
      return;
   }

   if( !str_cmp( arg2, "appendage" ) )
   {
     argument = one_argument(argument, arg3 );
     argument = one_argument(argument, arg4 );
     if( !argument || argument[0] == '\0' )
     {
        send_to_char( "Usage: setrace <type> appendage <idnum> <field> <value>\n\r", ch );
        return;
     }
     value = atoi(arg3);
     if( value < 0 || value >= race_table[sn]->top_appendage )
     {
        send_to_char( "Value not in range.\n\r", ch );
        return;
     }
     if( !str_cmp( arg4, "location" ) )
     {
        value2 = get_wflag( argument );
        if ( value2 < 0 || value2 > 31 )
           ch_printf( ch, "Unknown location: %s\n\r", argument );
        else
        {
          race_table[sn]->appendage[value]->location = 0;
          SET_BIT( race_table[sn]->appendage[value]->location, 1 << value2 );
        }
        send_to_char( "Done.\n\r", ch );
        return;
     }
     if( !str_cmp( arg4, "description" ) )
     {
        STRFREE( race_table[sn]->appendage[value]->description );
        race_table[sn]->appendage[value]->description = STRALLOC( argument );
        send_to_char( "Done.\n\r", ch );
        return;
     }
     if( !str_cmp( arg4, "genders" ) )
     {
        while ( argument[0] != '\0' )
        {
          argument = one_argument( argument, arg3 );
          value2 = get_gender( arg3 );
          if ( value2 == -1  )
               ch_printf( ch, "Unknown flag: %s\n\r", arg3 );
          else
               TOGGLE_BIT( race_table[sn]->appendage[value]->genders, value2);
        }
        send_to_char( "Done.\n\r", ch );
        return;
     }
   }
   if( !str_cmp( arg2, "low_height" ) )
   {
      if( is_number( argument ) )
          value = atoi(argument);
      else
          value = -1;
      if( value <= 50 || value > 300 )
      {
          send_to_char( "Value is not within range. Must be within 50 and 300 centimeters\n\r", ch );
          return;
      }
      if( value > race_table[sn]->high_height )
         race_table[sn]->high_height = value;
      race_table[sn]->low_height = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }  

   if( !str_cmp( arg2, "high_height" ) )
   {
      if( is_number( argument ) )
          value = atoi(argument);
      else
          value = -1;
      if( value < race_table[sn]->low_height || value > 300 )
      {
          send_to_char( "Value is not within range. Must be at least low height or 300 centimeters\n\r",ch);
          return;
      }
      race_table[sn]->high_height = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }   
   if( !str_cmp( arg2, "ears" ) )
   {
       argument = one_argument( argument, arg3 );
       argument = one_argument( argument, arg4 );
       if( !is_number(arg3 ) || argument[0] == '\0' )
       {
           send_to_char("Syntax: setrace <type> ears <id> <field> <value>\n\r", ch );
           return;
       }
       value = atoi(arg3);
       if( value < 0 || value >= race_table[sn]->top_ears )
       {
           send_to_char( "Value out of range.\n\r", ch );
           return;
       }
       if( !str_cmp( arg4, "mutation" ) )
       {
          value2 = -1;
          if( !str_cmp(argument, "true" ) )
             value2 = 1;
          else if( !str_cmp(argument, "false" ) )
             value2 = 0;
          else
             value2 = atoi(argument);

          if( value2 != 0 && value2 != 1 )
          {
             send_to_char( "For a mutation, value must be 0 for false, 1 for true.\n\r", ch );
             return;
          }
          race_table[sn]->ears[value]->mutation = value2;
          send_to_char( "Done.\n\r", ch );
          return;
       }
       if( !str_cmp( arg4, "genders" ) )
       {
          while ( argument[0] != '\0' )
          {
            argument = one_argument( argument, arg3 );
            value2 = get_gender( arg3 );
            if ( value2 == -1  )
                 ch_printf( ch, "Unknown flag: %s\n\r", arg3 );
            else
                 TOGGLE_BIT( race_table[sn]->ears[value]->genders, value2);
          }
          send_to_char( "Done.\n\r", ch );
          return;
       }
       if( !str_cmp( arg4, "description" ) )
       {
          STRFREE( race_table[sn]->ears[value]->description );
          race_table[sn]->ears[value]->description = STRALLOC( argument );
          send_to_char( "Done.\n\r", ch );
          return;
       }
       send_to_char("Syntax: setrace <type> ears <id> <field> <value>\n\r", ch );
       return;
   }
   if( !str_cmp( arg2, "lips" ) )
   {
       argument = one_argument( argument, arg3 );
       argument = one_argument( argument, arg4 );
       if( !is_number(arg3 ) || argument[0] == '\0' )
       {
           send_to_char("Syntax: setrace <type> lips <id> <field> <value>\n\r", ch );
           return;
       }
       value = atoi(arg3);
       if( value < 0 || value >= race_table[sn]->top_lips )
       {
           send_to_char( "Value out of range.\n\r", ch );
           return;
       }
       if( !str_cmp( arg4, "mutation" ) )
       {
          if( !is_number(argument ) )
          {
             send_to_char( "For a mutation, value must be 0 for false, 1 for true.\n\r", ch );
             return;
          }
          value2 = atoi(argument);
          if( value2 != 0 && value2 != 1 )
          {
             send_to_char( "For a mutation, value must be 0 for false, 1 for true.\n\r", ch );
             return;
          }
          race_table[sn]->lips[value]->mutation = value2;
          send_to_char( "Done.\n\r", ch );
          return;
       }
       if( !str_cmp( arg4, "genders" ) )
       {
          while ( argument[0] != '\0' )
          {
            argument = one_argument( argument, arg3 );
            value2 = get_gender( arg3 );
            if ( value2 == -1  )
                 ch_printf( ch, "Unknown flag: %s\n\r", arg3 );
            else
                 TOGGLE_BIT( race_table[sn]->lips[value]->genders, value2);
          }
          send_to_char( "Done.\n\r", ch );
          return;
       }
       if( !str_cmp( arg4, "description" ) )
       {
          STRFREE( race_table[sn]->lips[value]->description );
          race_table[sn]->lips[value]->description = STRALLOC( argument );
          send_to_char( "Done.\n\r", ch );
          return;
       }
       send_to_char("Syntax: setrace <type> lips <id> <field> <value>\n\r", ch );
       return;
   }   
   if( !str_cmp( arg2, "nose" ) )
   {
       argument = one_argument( argument, arg3 );
       argument = one_argument( argument, arg4 );
       if( !is_number(arg3 ) || argument[0] == '\0' )
       {
           send_to_char("Syntax: setrace <type> nose <id> <field> <value>\n\r", ch );
           return;
       }
       value = atoi(arg3);
       if( value < 0 || value >= race_table[sn]->top_nose )
       {
           send_to_char( "Value out of range.\n\r", ch );
           return;
       }
       if( !str_cmp( arg4, "mutation" ) )
       {
          value2 = -1;
          if( !str_cmp(argument, "true" ) )
             value2 = 1;
          else if( !str_cmp(argument, "false" ) )
             value2 = 0;
          else
             value2 = atoi(argument);
          if( value2 != 0 && value2 != 1 )
          {
             send_to_char( "For a mutation, value must be 0 for false, 1 for true.\n\r", ch );
             return;
          }
          race_table[sn]->noses[value]->mutation = value2;
          send_to_char( "Done.\n\r", ch );
          return;
       }
       if( !str_cmp( arg4, "genders" ) )
       {
          while ( argument[0] != '\0' )
          {
            argument = one_argument( argument, arg3 );
            value2 = get_gender( arg3 );
            if ( value2 == -1  )
                 ch_printf( ch, "Unknown flag: %s\n\r", arg3 );
            else
                 TOGGLE_BIT( race_table[sn]->noses[value]->genders, value2);
          }
          send_to_char( "Done.\n\r", ch );
          return;
       }
       if( !str_cmp( arg4, "description" ) )
       {
          STRFREE( race_table[sn]->noses[value]->description );
          race_table[sn]->noses[value]->description = STRALLOC( argument );
          send_to_char( "Done.\n\r", ch );
          return;
       }
       send_to_char("Syntax: setrace <type> nose <id> <field> <value>\n\r", ch );
       return;
   }
   if( !str_cmp( arg2, "skin_tone" ) )
   {
       argument = one_argument( argument, arg3 );
       argument = one_argument( argument, arg4 );
       if( !is_number(arg3 ) || argument[0] == '\0' )
       {
           send_to_char("Syntax: setrace <type> skin_tone <id> <field> <value>\n\r", ch );
           return;
       }
       value = atoi(arg3);
       if( value < 0 || value >= race_table[sn]->top_skin_tone )
       {
           send_to_char( "Value out of range.\n\r", ch );
           return;
       }
       if( !str_cmp( arg4, "mutation" ) )
       {
          value2 = -1;
          if( !str_cmp(argument, "true" ) )
             value2 = 1;
          else if( !str_cmp(argument, "false" ) )
             value2 = 0;
          else
             value2 = atoi(argument);

          if( value2 != 0 && value2 != 1 )
          {
             send_to_char( "For a mutation, value must be 0 for false, 1 for true.\n\r", ch );
             return;
          }
          race_table[sn]->skin_tone[value]->mutation = value2; 
          send_to_char( "Done.\n\r", ch );
          return;
       }
       if( !str_cmp( arg4, "genders" ) )
       {
          while ( argument[0] != '\0' )
          {
            argument = one_argument( argument, arg3 );
            value2 = get_gender( arg3 );
            if ( value2 == -1  )
                 ch_printf( ch, "Unknown flag: %s\n\r", arg3 );
            else
                 TOGGLE_BIT( race_table[sn]->skin_tone[value]->genders, value2);
          }
          send_to_char( "Done.\n\r", ch ); 
          return;
       }
       if( !str_cmp( arg4, "description" ) )
       {
          STRFREE( race_table[sn]->skin_tone[value]->description );
          race_table[sn]->skin_tone[value]->description = STRALLOC( argument );
          send_to_char( "Done.\n\r", ch );    
          return;
       }
       send_to_char("Syntax: setrace <type> skin_tone <id> <field> <value>\n\r", ch );
       return;
   }

   if( !str_cmp( arg2, "skin_type" ) )
   {
       argument = one_argument( argument, arg3 );
       argument = one_argument( argument, arg4 );
       if( !is_number(arg3) || argument[0] == '\0' )
       {
           send_to_char("Syntax: setrace <type> skin_type <id> <field> <value>\n\r", ch );
           return;
       }
       value = atoi(arg3);
       if( value < 0 || value >= race_table[sn]->top_skin_type )
       {
           send_to_char( "Skin type out of range.\n\r", ch );
           return;
       }
       if( !str_cmp( arg4, "mutation" ) )
       {
          value2 = -1; 
          if( !str_cmp(argument, "true" ) )
             value2 = 1;
          else if( !str_cmp(argument, "false" ) )
             value2 = 0;
          else
             value2 = atoi(argument);
          if( value2 != 0 && value2 != 1 )
          {
             send_to_char( "For a mutation, value must be 0 for false, 1 for true.\n\r", ch );
             return;
          }
          race_table[sn]->skin_type[value]->mutation = value2; 
          send_to_char( "Done.\n\r", ch );
          return;
       }
       if( !str_cmp( arg4, "genders" ) )
       {
          while ( argument[0] != '\0' )
          {
            argument = one_argument( argument, arg3 );
            value2 = get_gender( arg3 );
            if ( value2 == -1  )
                 ch_printf( ch, "Unknown flag: %s\n\r", arg3 );
            else
                 TOGGLE_BIT( race_table[sn]->skin_type[value]->genders, value2);
          }
          send_to_char( "Done.\n\r", ch );
          return;
       }
       if( !str_cmp( arg4, "description" ) )
       {
          STRFREE( race_table[sn]->skin_type[value]->description );
          race_table[sn]->skin_type[value]->description = STRALLOC( argument );
          send_to_char( "Done.\n\r", ch );    
          return;
       }
       send_to_char("Syntax: setrace <type> skin_type <id> <field> <value>\n\r", ch );
       return;
   }

   if( !str_cmp( arg2, "hair_color" ) )
   {
       argument = one_argument( argument, arg3 );
       argument = one_argument( argument, arg4 );
       if( !is_number(arg3 ) || argument[0] == '\0' )
       {
           send_to_char("Syntax: setrace <type> hair_color <id> <field> <value>\n\r", ch );
           return;
       }
       value = atoi(arg3);
       if( value < 0 || value >= race_table[sn]->top_hair_color )
       {
           send_to_char( "Value out of range.\n\r", ch );
           return;
       }
       if( !str_cmp( arg4, "mutation" ) )
       {
          value2 = -1;
          if( !str_cmp(argument, "true" ) )
             value2 = 1;
          else if( !str_cmp(argument, "false" ) )
             value2 = 0;
          else
             value2 = atoi(argument);
          if( value2 != 0 && value2 != 1 )
          {
             send_to_char( "For a mutation, value must be 0 for false, 1 for true.\n\r", ch );
             return;
          }
          race_table[sn]->hair_color[value]->mutation = value2; 
          send_to_char( "Done.\n\r", ch );
          return;
       }
       if( !str_cmp( arg4, "genders" ) )
       {
          while ( argument[0] != '\0' )
          {
            argument = one_argument( argument, arg3 );
            value2 = get_gender( arg3 );
            if ( value2 == -1  )
                 ch_printf( ch, "Unknown flag: %s\n\r", arg3 );
            else
                 TOGGLE_BIT( race_table[sn]->hair_color[value]->genders, value2);
          }
          send_to_char( "Done.\n\r", ch );
          return;
       }
       if( !str_cmp( arg4, "description" ) )
       {
          STRFREE( race_table[sn]->hair_color[value]->description );
          race_table[sn]->hair_color[value]->description = STRALLOC( argument );
          send_to_char( "Done.\n\r", ch );    
          return;
       }
       send_to_char("Syntax: setrace <type> hair_color <id> <field> <value>\n\r", ch );
       return;
   }

   if( !str_cmp( arg2, "eye_color" ) )
   {
       argument = one_argument( argument, arg3 );
       argument = one_argument( argument, arg4 );
       if( !is_number(arg3 ) || argument[0] == '\0' )
       {
           send_to_char("Syntax: setrace <type> eye_color <id> <field> <value>\n\r", ch );
           return;
       }
       value = atoi(arg3);
       if( value < 0 || value >= race_table[sn]->top_eye_color )
       {
           send_to_char( "Value out of range.\n\r", ch );
           return;
       }
       if( !str_cmp( arg4, "mutation" ) )
       {
          value2 = -1;
          if( !str_cmp(argument, "true" ) )
             value2 = 1;
          else if( !str_cmp(argument, "false" ) )
             value2 = 0;
          else
             value2 = atoi(argument);

          if( value2 != 0 && value2 != 1 )
          {
             send_to_char( "For a mutation, value must be 0 for false, 1 for true.\n\r", ch );
             return;
          }
          race_table[sn]->eye_color[value]->mutation = value2; 
          send_to_char( "Done.\n\r", ch );
          return;
       }
       if( !str_cmp( arg4, "genders" ) )
       {
          while ( argument[0] != '\0' )
          {
            argument = one_argument( argument, arg3 );
            value2 = get_gender( arg3 );
            if ( value2 == -1  )
                 ch_printf( ch, "Unknown flag: %s\n\r", arg3 );
            else
                 TOGGLE_BIT( race_table[sn]->eye_color[value]->genders, value2);
          }
          send_to_char( "Done.\n\r", ch );
          return;
       }
       if( !str_cmp( arg4, "description" ) )
       {
          STRFREE( race_table[sn]->eye_color[value]->description );
          race_table[sn]->eye_color[value]->description = STRALLOC( argument );
          send_to_char( "Done.\n\r", ch );    
          return;
       }
       send_to_char("Syntax: setrace <type> eye_color <id> <field> <value>\n\r", ch );
       return;
   }
   if( !str_cmp( arg2, "str" ) )
   {
      value = atoi(argument);
      if( abs(value) > 10 )
      {
         send_to_char( "No modifications past ten are allowed.\n\r", ch );
         return;
      }
      race_table[sn]->att_bonuses[ATTRIBUTE_STR] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp( arg2, "dex" ) )
   {
      value = atoi(argument);
      if( abs(value) > 10 )
      {
         send_to_char( "No modifications past ten are allowed.\n\r", ch );
         return;
      }
      race_table[sn]->att_bonuses[ATTRIBUTE_DEX] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp( arg2, "con" ) )
   {
      value = atoi(argument);
      if( abs(value) > 10 )
      {
         send_to_char( "No modifications past ten are allowed.\n\r", ch );
         return;
      }
      race_table[sn]->att_bonuses[ATTRIBUTE_CON] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp( arg2, "wis" ) )
   {
      value = atoi(argument);
      if( abs(value) > 10 )
      {
         send_to_char( "No modifications past ten are allowed.\n\r", ch );
         return;
      }
      race_table[sn]->att_bonuses[ATTRIBUTE_WIS] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp( arg2, "int" ) )
   {
      value = atoi(argument);
      if( abs(value) > 10 )
      {
         send_to_char( "No modifications past ten are allowed.\n\r", ch );
         return;
      }
      race_table[sn]->att_bonuses[ATTRIBUTE_INT] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp( arg2, "cha" ) )
   {
      value = atoi(argument);
      if( abs(value) > 10 )
      {
         send_to_char( "No modifications past ten are allowed.\n\r", ch );
         return;
      }
      race_table[sn]->att_bonuses[ATTRIBUTE_CHA] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp( arg2, "lck" ) )
   {
      value = atoi(argument);
      if( abs(value) > 10 )
      {
         send_to_char( "No modifications past ten are allowed.\n\r", ch );
         return;
      }
      race_table[sn]->att_bonuses[ATTRIBUTE_LCK] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp( arg2, "frc" ) )
   {
      send_to_char( "Currently disabled.\n\r", ch );
      return;
   }

   if( !str_cmp( arg2, "eyes" ) )
   {
      value = atoi( argument );
      if( value < 0 || value > 10 )
      {
        send_to_char( "Must be within 0-10.\n\r", ch );
        return;
      }
      race_table[sn]->eyes = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp(arg2, "numears" ) )
   {
      value = atoi( argument );
      if( value < 0 || value > 10 )
      {
        send_to_char( "Must be within 0-10.\n\r", ch );
        return;
      }
      race_table[sn]->numears = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp(arg2, "mouths" ) )
   {
      value = atoi( argument );
      if( value < 0 || value > 10 )
      {
        send_to_char( "Must be within 0-10.\n\r", ch );
        return;
      }
      race_table[sn]->mouths = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp(arg2, "numnoses" ) )
   {
      value = atoi( argument );
      if( value < 0 || value > 10 )
      {
        send_to_char( "Must be within 0-10.\n\r", ch );
        return;
      }
      race_table[sn]->numnoses = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }

   if( !str_cmp(arg2, "fingers" ) )
   {
      value = atoi( argument );
      if( value < 0 || value > 10 )
      {
        send_to_char( "Must be within 0-10.\n\r", ch );
        return;
      }
      race_table[sn]->fingers = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp(arg2, "toes" ) )
   {
      value = atoi( argument );
      if( value < 0 || value > 10 )
      {
        send_to_char( "Must be within 0-10.\n\r", ch );
        return;
      }
      race_table[sn]->toes = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   do_setrace( ch, "" );
   return;

}

RACE_DATA *get_race_by_name( char *name )
{
   int x;

   for( x = 0; x < top_race; x++ )
   {
      if( !str_cmp( name, race_table[x]->name ) )
         return race_table[x];
   }
   return NULL;
}

RACE_DATA *get_race_by_sn( int sn )
{
   if( sn < 0 || sn >= top_race )
      return NULL;
   if( race_table[sn] )
      return race_table[sn];
   return NULL;
}

int get_race_sn( char *name )
{
   int x;

   for( x = 0; x < top_race; x++ )
   {
      if( !str_cmp( name, race_table[x]->name ) )
         return x;
   }
   return -1;
}

int get_gender( char *name )
{
   if( !str_cmp( name, "male" ) )
      return GENDER_MALE;
   if( !str_cmp( name, "female" ) ) 
      return GENDER_FEMALE;
   if( !str_cmp( name, "neutral" ) ) 
      return GENDER_NEUTRAL;
   return -1;
}

void do_makerace( CHAR_DATA *ch, char *argument )
{
   RACE_DATA *race;
   int x;

   if( argument[0] == '\0' )
   {
      send_to_char("Syntax: makerace <name>\n\r", ch);
      return;
   }
   if(top_weapon >= MAX_RACE)
   {
      send_to_char("To make more races, update hardcoded maximum.", ch);
      return;
   }
   if((race = get_race_by_name(argument)) != NULL )
   {
      send_to_char("Race already exists.\n\r", ch);
      return;
   }
   CREATE(race, RACE_DATA, 1);
   /* Initialize the race */
   race->name      = STRALLOC(argument);
   race->sn        = top_race;
   race->affected  = 0;
   race->suscept   = 0;
   race->immune    = 0;
   race->resist    = 0;
   race->flags     = 0;
   race->wearlocs  = 0;
   race->genders   = 0;
   race->top_appendage = 0;
   race->top_eye_color = 0;
   race->top_hair_color = 0;
   race->top_skin_tone = 0;
   race->top_skin_type = 0;
   race->top_ears   = 0;
   race->top_lips   = 0;
   race->top_nose   = 0;
   race->low_height = 50;
   race->high_height = 50;
   race->eyes     = 2;
   race->toes     = 5;
   race->fingers  = 5;
   race->numnoses    = 1;
   race->mouths   = 1;
   race->numears     = 2;
   race->facial_hair = 0;
   for( x = 0; x < MAX_ATTRIBUTE; x++ )
      race->att_bonuses[x] = 0;  
   /* Done initialization. */
   race_table[top_race] = race;
   top_race++;
   save_races( );
   send_to_char("Done.\n\r", ch);
   return;
}


char *flag_genders( int bitvector )
{
    static char buf[MAX_STRING_LENGTH];

    if( bitvector <= 0 )
       bitvector = 0;
    buf[0] = '\0';
    sprintf( buf, "%s%s%s", 
                    IS_SET( bitvector, GENDER_MALE )    ? "Male "   : "",
                    IS_SET( bitvector, GENDER_FEMALE )  ? "Female "  : "",
                    IS_SET( bitvector, GENDER_NEUTRAL ) ? "Neutral " : "" );
    return buf;
}


void set_basic_racial_stats( CHAR_DATA *ch )
{
   RACE_DATA *race;
   race = race_table[ch->race];

   /* set the defaults, then check for inaccuracies. */
   ch->height = race_table[ch->race]->low_height;
   ch->mod_height = 0;
   ch->skin_type = 0;
   ch->mod_skin_type = -1;
   ch->skin_tone = 0;
   ch->mod_skin_tone = -1;
   ch->eye_color = 0;
   ch->mod_eye_color = -1;
   ch->hair_color = 0;
   ch->mod_hair_color = -1;
   ch->nose = 0;
   ch->mod_nose = -1;
   ch->ears = 0;
   ch->mod_ears = -1;
   ch->lips = 0;
   ch->mod_lips = -1;

   ch->alignment = 0;

   /* Skin Type */
   if( race->top_skin_type > 0 )
   {
      int loop;
      bool has_field = FALSE;
      for( loop = 0; loop < race->top_skin_type; loop++ )
      {
         if( IS_SET( race->skin_type[loop]->genders, (1 << ch->sex) ) )
         {
            if( loop != ch->skin_type )
               ch->skin_type = loop;
            has_field = TRUE;
            break;
         }
      }
      if( !has_field ) 
         ch->skin_type = -1;
   }
   else
      ch->skin_type = -1;
   /* Skin Tone */
   if( race->top_skin_type > 0 )
   {
      int loop;
      bool has_field = FALSE;
      for( loop = 0; loop < race->top_skin_tone; loop++ )
      {
         if( IS_SET( race->skin_type[loop]->genders, (1 << ch->sex) ) )
         {
            if( loop != ch->skin_tone )
               ch->skin_tone = loop;
            has_field = TRUE;
            break;
         }
      }
      if( !has_field ) 
         ch->skin_tone = -1;
   }
   else
      ch->skin_tone = -1;
   /* Eye Color */
   if( race->top_eye_color > 0 )
   {
      int loop;
      bool has_field = FALSE;
      for( loop = 0; loop < race->top_eye_color; loop++ )
      {
         if( IS_SET( race->eye_color[loop]->genders, (1 << ch->sex) ) )
         {
            if( loop != ch->eye_color )
               ch->eye_color = loop;
            has_field = TRUE;
            break;
         }
      }
      if( !has_field ) 
         ch->eye_color = -1;
   }
   else
      ch->eye_color = -1;
   /* Hair Color */
   if( race->top_hair_color > 0 && !IS_SET( race->flags, RACE_HAIRLESS ) )
   {
      int loop;
      bool has_field = FALSE;
      for( loop = 0; loop < race->top_hair_color; loop++ )
      {
         if( IS_SET( race->hair_color[loop]->genders, (1 << ch->sex) ) )
         {
            if( loop != ch->hair_color)
               ch->hair_color = loop;
            has_field = TRUE;
            break;
         }
      }
      if( !has_field ) 
         ch->hair_color = -1;
   }
   else
      ch->hair_color = -1;
   /* Nose */
   if( race->top_nose > 0 )
   {
      int loop;
      bool has_field = FALSE;
      for( loop = 0; loop < race->top_nose; loop++ )
      {
         if( IS_SET( race->noses[loop]->genders, (1 << ch->sex) ) )
         {
            if( loop != ch->nose )
               ch->nose = loop;
            has_field = TRUE;
            break;
         }
      }
      if( !has_field ) 
         ch->nose = -1;
   }
   else
      ch->nose = -1;
   /* Ears */
   if( race->top_ears > 0 )
   {
      int loop;
      bool has_field = FALSE;
      for( loop = 0; loop < race->top_ears; loop++ )
      {
         if( IS_SET( race->ears[loop]->genders, (1 << ch->sex) ) )
         {
            if( loop != ch->ears )
               ch->ears = loop;
            has_field = TRUE;
            break;
         }
      }
      if( !has_field ) 
         ch->ears = -1;
   }
   else
      ch->ears = -1;
   /* Lips */
   if( race->top_lips > 0 )
   {
      int loop;
      bool has_field = FALSE;
      for( loop = 0; loop < race->top_lips; loop++ )
      {
         if( IS_SET( race->lips[loop]->genders, (1 << ch->sex) ) )
         {
            if( loop != ch->lips )
               ch->lips = loop;
            has_field = TRUE;
            break;
         }
      }
      if( !has_field ) 
         ch->lips = -1;
   }
   else
      ch->lips = -1;

   if( number_percent() < 10 )
   {
      ch->mutations = 1;
      if( number_percent() < 5 )
         ch->mutations = 2;
   }
}

void do_makehome( CHAR_DATA *ch, char *argument )
{
   
    ROOM_INDEX_DATA *pRoomIndex;
    char buf[MAX_STRING_LENGTH];
    HOME_DATA *home;
    int vnum = atoi(argument);
    int idnum = last_home->idnum + 1;

    if( (home = get_home_by_vnum( vnum ) ))
    {
       ch_printf( ch, "A home on that vnum already exists with ID %d.\n\r", home->idnum );
       return;
    }
    
    if( (pRoomIndex = get_room_index( vnum )) )
    {
       if( IS_SET( pRoomIndex->room_flags, ROOM_PLR_HOME ) )
       {
          sprintf( buf, "Home in room %d reset.", pRoomIndex->vnum );
          log_string( buf );
          REMOVE_BIT(pRoomIndex->room_flags, ROOM_PLR_HOME);
          SET_BIT(pRoomIndex->room_flags, ROOM_EMPTY_HOME);
          STRFREE( pRoomIndex->name );
          pRoomIndex->name = STRALLOC( "Empty Home" );
       }
       if( IS_SET( pRoomIndex->room_flags, ROOM_EMPTY_HOME ) )
       {
          CREATE( home, HOME_DATA, 1 );
          home->idnum = idnum;
          LINK( home, first_home, last_home, next, prev );
          home->account = str_dup( "" );
          home->player  = str_dup( "" );
          home->firstroom = pRoomIndex->vnum;
          home->lastroom  = pRoomIndex->vnum;
          ch_printf( ch, "Home creation successful, with idnum %d.\n\r", idnum );
          save_all_homes();
          return; 
       }
       ch_printf( ch, "Room is not setup as an empty home. Set that flag first.\n\r" );
       return;
    }
    ch_printf( ch, "Vnum does not return a valid room, create it first.\n\r" );
    return;
}

void do_sethome( CHAR_DATA *ch, char *argument )
{
   
    ROOM_INDEX_DATA *pRoomIndex;
    ROOM_INDEX_DATA *temp;
    char buf[MAX_STRING_LENGTH];
    HOME_DATA *home;
    HOME_DATA *home2;
    int vnum;
    int idnum;
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];


    if(!str_cmp(argument, "save") )
    {
       send_to_char("Done.\n\r", ch);
       save_all_homes();
       return;
    }
    if( argument[0] == '\0' )
    {
       ch_printf( ch, "Syntax: sethome <idnum> <field> <value>\n\r" );
       ch_printf( ch, "  Fields: firstroom, lastroom.\n\r" );
       ch_printf( ch, "Syntax: sethome save\n\r" );
       ch_printf( ch, "Syntax: sethome <idnum> clear\n\r" );
       ch_printf( ch, "  Clearing a home will set the room values to 0.\n\r" );
       return;
    }

    argument = one_argument( argument, arg1 );
    argument = one_argument( argument, arg2 );

    if( argument[0] == '\0' && !str_cmp( arg2, "clear" ) )
    { 
       ch_printf( ch, "Syntax: sethome <idnum> <field> <value>\n\r" );
       ch_printf( ch, "  Fields: firstroom, lastroom.\n\r" );
       ch_printf( ch, "Syntax: sethome save\n\r" );
       ch_printf( ch, "Syntax: sethome <idnum> clear\n\r" );
       ch_printf( ch, "  Clearing a home will set the room values to 0.\n\r" );
       return;
    }
    
    idnum = atoi(arg1);

    home = get_home_by_idnum( idnum );
    if( !home )
    {
       ch_printf( ch, "That home does not exist.\n\r" );
       return;
    }
    
    if( !str_cmp( arg2, "clear" ) )
    {
       ch_printf( ch, "Done.\n\r" );
       home->firstroom = 0;
       home->lastroom  = 0;
       save_home_data( home );
       return;
    }
    
    if( !str_cmp( arg2, "firstroom" ) )
    {
       pRoomIndex = get_room_index( atoi(argument ) );
       if( !pRoomIndex )
       {
         ch_printf( ch, "That room does not exist.\n\r" );
         return;
       }
       if( !IS_SET(pRoomIndex->room_flags, ROOM_PLR_HOME ) && !IS_SET( pRoomIndex->room_flags, ROOM_EMPTY_HOME ) )  
       {
         ch_printf( ch, "That room is not marked as a player home.\n\r" );
         return;
       }
       if(( home2 = get_home_by_vnum( pRoomIndex->vnum ) ) )
       {
          if( home2 != home )
          {
             ch_printf( ch, "Room belongs to another home.\n\r" );
             return;
          }
       }
       if( home->lastroom < pRoomIndex->vnum )
       {
          ch_printf( ch, "Lastroom before firstroom, updating to firstroom.\n\r" );
          ch_printf( ch, "Done.\n\r" );
          home->lastroom = pRoomIndex->vnum;
          home->firstroom = pRoomIndex->vnum;
          save_home_data( home );
          return; /* Shouldn't need anything more here since we know its not interfering with another home. */
       }
       if( (home->lastroom - home->firstroom ) > 25 )
       {
          ch_printf( ch, "Homes must contain no more than 25 rooms and must be sequential.\n\r" );
          return;
       }
       /* now we do the continuity check */
       if( home_within_range( home, pRoomIndex->vnum, home->lastroom ) )
       {
          ch_printf( ch, "Unable to comply, range interferes with at least one other home.\n\r" );
          return;
       }
       for( vnum = pRoomIndex->vnum; vnum < home->lastroom; vnum++ )
       {
          temp = get_room_index( vnum );
          if( !temp )
          {
             ch_printf( ch, "Unable to comply, room %d does not exist.\n\r", vnum );
             return;
          }
          if( !IS_SET( temp->room_flags, ROOM_PLR_HOME ) && !IS_SET( temp->room_flags, ROOM_EMPTY_HOME) )
          {
             ch_printf( ch, "Unable to comply, room %d is not set as a home.\n\r", vnum );
             return;
          }
       }
       ch_printf( ch, "Done.\n\r" );
       home->firstroom = pRoomIndex->vnum;
       save_home_data( home );
       return;
    }

    if( !str_cmp( arg2, "lastroom" ) )
    {
       pRoomIndex = get_room_index( atoi(argument ) );
       if( !pRoomIndex )
       {
         ch_printf( ch, "That room does not exist.\n\r" );
         return;
       }
       if( !IS_SET(pRoomIndex->room_flags, ROOM_PLR_HOME ) && !IS_SET( pRoomIndex->room_flags, ROOM_EMPTY_HOME ) )  
       {
         ch_printf( ch, "That room is not marked as a player home.\n\r" );
         return;
       }
       if( (home2 = get_home_by_vnum( pRoomIndex->vnum )) )
       {
          if( home2 != home )
          {
             ch_printf( ch, "Room belongs to another home.\n\r" );
             return;
          }
       }
       if( home->firstroom > pRoomIndex->vnum )
       {
          ch_printf( ch, "Firstroom after lastroom, updating to firstroom.\n\r" );
          ch_printf( ch, "Done.\n\r" );
          home->lastroom = pRoomIndex->vnum;
          home->firstroom = pRoomIndex->vnum;
          save_home_data( home );
          return; /* Shouldn't need anything more here since we know its not interfering with another home. */
       }
       if( (home->lastroom - home->firstroom ) > 25 )
       {
          ch_printf( ch, "Homes must contain no more than 25 rooms, and must be sequential.\n\r" );
          return;
       }
       /* now we do the continuity check */
       if( home_within_range( home, home->firstroom, pRoomIndex->vnum ) )
       {
          ch_printf( ch, "Unable to comply, range interferes with at least one other home.\n\r" );
          return;
       }
       for( vnum = home->firstroom; vnum < pRoomIndex->vnum; vnum++ )
       {
          temp = get_room_index( vnum );
          if( !temp )
          {
             ch_printf( ch, "Unable to comply, room %d does not exist.\n\r", vnum );
             return;
          }
          if( !IS_SET( temp->room_flags, ROOM_PLR_HOME ) && !IS_SET( temp->room_flags, ROOM_EMPTY_HOME) )
          {
             ch_printf( ch, "Unable to comply, room %d is not set as a home.\n\r", vnum );
             return;
          }
       }
       ch_printf( ch, "Done.\n\r" );
       home->lastroom = pRoomIndex->vnum;
       save_home_data( home );
       return;
    }
    do_sethome( ch, "" );
    return;
}

bool home_within_range( HOME_DATA *original, int lo, int hi )
{
   HOME_DATA *home;
   int x;
   for( home = first_home; home; home = home->next )
   {
      if( home == original )
         continue;
      for( x = lo; x <= hi; x++ )
      {
         if( home->firstroom <= x && home->lastroom >= x )
            return TRUE;
      }
   }
   return FALSE;
}

void do_profile( CHAR_DATA *ch, char *argument )
{
   RACE_DATA *race = race_table[ch->race];
 
   if( IS_NPC(ch ))
      return;
   ch_printf( ch,    "&wRacial profile for &w&z%s\n\r", ch->name );
   ch_printf( ch,    "&w%-17s &w&z|&w %d cm\n\r", "Height", ch->height );
   ch_printf( ch,    "&w%-17s &w&z|&w %d years\n\r", "Age", ch->pcdata->age );
   if( ch->skin_type != -1 && race->top_skin_type > ch->skin_type )
      ch_printf( ch, "&w%-17s &w&z|&w %-20s\n\r", "Skin Type", race->skin_type[ch->skin_type]->description );
   else
      ch_printf( ch, "&w%-17s &w&z|&w %-20s\n\r", "Skin Type", "Unavailable" );
   if( ch->skin_tone != -1 && race->top_skin_tone > ch->skin_tone )
      ch_printf( ch, "&w%-17s &w&z|&w %-20s\n\r", "Skin Tone", race->skin_tone[ch->skin_tone]->description );
   else
      ch_printf( ch, "&w%-17s &w&z|&w %-20s\n\r", "Skin Tone", "Unavailable" );
   if( ch->eye_color != -1 && race->top_eye_color > ch->eye_color )
      ch_printf( ch, "&w%-17s &w&z|&w %-20s\n\r", "Eye Color", race->eye_color[ch->eye_color]->description );
   else
      ch_printf( ch, "&w%-17s &w&z|&w %-20s\n\r", "Eye Color", "Unavailable" );
   if( ch->hair_color != -1 && race->top_hair_color > ch->hair_color )
      ch_printf( ch, "&w%-17s &w&z|&w %-20s\n\r", "Hair Color", race->hair_color[ch->hair_color]->description );
   else
      ch_printf( ch, "&w%-17s &w&z|&w %-20s\n\r", "Hair Color", "Unavailable" );
   if( ch->nose != -1 && race->top_nose > ch->nose )
      ch_printf( ch, "&w%-17s &w&z|&w %-20s\n\r", "Nose", race->noses[ch->nose]->description );
   else
      ch_printf( ch, "&w%-17s &w&z|&w %-20s\n\r", "Nose", "Unavailable" );
   if( ch->ears != -1 && race->top_ears > ch->ears )
      ch_printf( ch, "&w%-17s &w&z|&w %-20s\n\r", "Ears", race->ears[ch->ears]->description );
   else
      ch_printf( ch, "&w%-17s &w&z|&w %-20s\n\r", "Ears", "Unavailable" );
   if( ch->lips != -1 && race->top_lips > ch->lips )
      ch_printf( ch, "&w%-17s &w&z|&w %-20s\n\r", "Lips", race->lips[ch->lips]->description );
   else
      ch_printf( ch, "&w%-17s &w&z|&w %-20s\n\r", "Lips", "Unavailable" );
   return;
}

bool check_detonator_range( OBJ_DATA *detonator, OBJ_DATA *grenade )
{
   AREA_DATA   *detonator_area,   *grenade_area;
   PLANET_DATA *detonator_planet, *grenade_planet;
   SPACE_DATA  *detonator_system, *grenade_system;
   SHIP_DATA   *detonator_ship,   *grenade_ship;
   ROOM_INDEX_DATA   *room;
   OBJ_DATA    *temp_obj;
   
   room = NULL;
   temp_obj = detonator;
 
   if( detonator->in_obj )
   {
      while( detonator->in_obj )
          detonator = detonator->in_obj;
   } 
   if( detonator->in_room )
       room = detonator->in_room;
   else if( detonator->carried_by )
       room = detonator->carried_by->in_room;
   detonator = temp_obj;

   if( room == NULL )
   {
      bug( "Detonator is nowhere!", 0 );
      return FALSE;
   }

   detonator_area = room->area;
   if( room->area->planet )
   {
       detonator_planet = room->area->planet;
       detonator_system = room->area->planet->starsystem;
   }
   else if( (detonator_ship = ship_from_vnum(room->vnum)) != NULL )
   {
       if( detonator_ship->starsystem )
          detonator_system = detonator_ship->starsystem;
       if( detonator_ship->in_room )
       {
          if( detonator_ship->in_room->area->planet )
             detonator_planet = detonator_ship->in_room->area->planet;
       }
   }
   room = NULL;
   temp_obj = grenade;
 
   if( grenade->in_obj )
   {
      while( grenade->in_obj )
          grenade = grenade->in_obj;
   } 
   if( grenade->in_room )
       room = grenade->in_room;
   else if( grenade->carried_by )
       room = grenade->carried_by->in_room;
   grenade = temp_obj;

   if( room == NULL )
   {
      bug( "Grenade is nowhere!", 0 );
      return FALSE;
   }

   grenade_area = room->area;
   if( room->area->planet )
   {
       grenade_planet = room->area->planet;
       grenade_system = room->area->planet->starsystem;
   }
   else if( (grenade_ship = ship_from_vnum(room->vnum)) != NULL )
   {
       if( grenade_ship->starsystem )
           grenade_system = grenade_ship->starsystem;
       else if( grenade_ship->in_room )
       {
          if( grenade_ship->in_room->area->planet )
              grenade_planet = room->area->planet;
       }
   }

   /* Same area but not in a space craft */
   if( detonator_area   == grenade_area 
   &&  detonator_ship   == NULL
   &&  grenade_ship     == NULL )
       return TRUE;
   /* Same planet */
   if( detonator_planet && grenade_planet
   &&  detonator_planet == grenade_planet )
       return TRUE;
   /* Same system */
   if( detonator_system && grenade_system
   &&  detonator_system == grenade_system )
       return TRUE;
   /* Or same ship */
   if( detonator_ship   && grenade_ship
   &&  detonator_ship   == grenade_ship )
       return TRUE;
   return FALSE;
}

void do_check_detonator( CHAR_DATA *ch, char *argument )
{
   OBJ_DATA *detonator, *obj;
   int chance, count;   
   bool detonated = FALSE;
   char buf[MAX_STRING_LENGTH];

   if( !IS_NPC( ch ) && !knows_skill(ch, gsn_detonators) )
   {
      ch_printf( ch, "You have no idea how to do that.\n\r" );
      return;
   }

   if( (detonator = get_obj_wear( ch, argument )) == NULL ) 
      detonator = get_obj_carry( ch, argument );

   if( !detonator )
   {
      ch_printf( ch, "Check which detonator?\n\r" );
      return;
   }

   if( detonator->item_type != ITEM_DETONATOR )
   {
      ch_printf( ch, "That's not a detonator.\n\r" );
      return;
   }

   if( chance < number_percent() )
   {
      if( number_percent() < 50 || detonator->value[5] <= 0 )
         ch_printf( ch, "Careful, you might accidentally trigger an explosive.\n\r" );
      else /* Accidental trigger */
      {
         ch_printf( ch, "You're fairly certain you triggered something.\n\r" );
         obj = detonator->first_triggered;
         while( !detonated )
         {
            if( obj == NULL )
               obj = detonator->first_triggered;
            if( number_percent() >= 50 )
            {
               detonated = TRUE;
               if( check_detonator_range( obj, detonator ) )
               {
                   /* are we in the same spot ? */
                   if( ch->in_room == obj->in_room || obj->carried_by == ch )
                   {
                       if( IS_SET( obj->value[4], TRIGGER_SAFELINK ) ) /* Lucky son of a bitch */
                       {
                           act( AT_RED, "$p flashes a red signal.", ch, obj, NULL, TO_ROOM );
                           act( AT_RED, "$p flashes a red signal.", ch, obj, NULL, TO_CHAR );
                       }
                       else
                           explode( obj );
                   }
                   else
                      explode( obj );
               }       
               else
               {
                   UNLINK( obj, detonator->first_triggered, detonator->last_triggered, next_triggered, prev_triggered );
                   obj->value[5] = 0;
               }
            }
            else
               obj = obj->next_triggered;
         }
      }
      learn_from_failure(ch, gsn_detonators );
      WAIT_STATE(ch, PULSE_VIOLENCE);
      return;
   }

   if( detonator->value[5] == 0 )
      ch_printf( ch, "There are no explosives rigged to this detonator.\n\r" );
   else
   {
      count = 0;
      obj = detonator->first_triggered;
      while( obj )
      {
          sprintf( buf, "%2d) %s\n\r", ++count, obj->short_descr );
          ch_printf( ch, buf );
          obj = obj->next_triggered;
      }
   }
   learn_from_success( ch, gsn_detonators );
   WAIT_STATE(ch, PULSE_VIOLENCE );
   return;
}

OBJ_DATA *find_ammo_loader( OBJ_DATA *loader, OBJ_DATA *weapon, int type )
{
   OBJ_DATA *temp;

   for( temp = loader->first_content; temp; temp = temp->next_content )
   {
       if( temp->item_type == type )
       {
           if( type == ITEM_GRENADE )
           {
               if ( (get_obj_weight( temp ) / temp->count)
                  + (get_obj_weight( weapon ) / weapon->count )
                  >  weapon->value[0] )
                     continue;
               return temp;
           }
           if( type == ITEM_SLUGAMMO && weapon->value[2] != temp->value[1] )
               continue;
           if( temp->value[0] > weapon->value[5] && type != ITEM_BATTERY )
               continue;
           return temp;
       }
   }
   return NULL;
}

bool check_speedload( CHAR_DATA *ch, OBJ_DATA *weapon )
{
   OBJ_DATA *ammo = NULL, *obj, *temp;
   int ammo_type, learned, chance;
   bool found = FALSE;
   int count = 0;

   if( IS_NPC(ch) ) 
       learned = 100;
   else 
       learned = get_skill_percent(ch, gsn_speedload);

   if( learned <= 0 )
       return FALSE;

   if( weapon->item_type == ITEM_WEAPON )
   {
      if( weapon->value[3] < 0 || weapon->value[3] >= top_weapon ) 
          return FALSE;

      ammo_type = get_ammo_type(weapon);
      if( ammo_type == -1 )
         return FALSE;
   }
   else if( weapon->item_type == ITEM_GRENADE_LAUNCHER )
   {
      count = 0;
      /* I want to know how many items are in that launcher already */
      for( temp = weapon->first_content; temp; temp = temp->next_content )
          count++;
      if( count >= weapon->value[5] )
          return FALSE;
      ammo_type = ITEM_GRENADE;
   }
   else
      return FALSE;

   for( obj = ch->first_carrying; obj; obj = temp->next_content )
   {
       temp = obj;
       if( obj->wear_loc == WEAR_NONE )
           continue;
       if( obj->item_type != ITEM_SPEED_LOADER )
           continue;
       ammo = find_ammo_loader( obj, weapon, ammo_type );
       if( ammo != NULL  )
       {
           found = TRUE;
           break;
       }
   }
   if( !found )
       return FALSE;
         
   if( number_percent() > learned )
   {
       learn_from_failure( ch, gsn_speedload );
       return FALSE;
   }
   separate_obj( ammo );
   if( weapon->item_type == ITEM_WEAPON ) 
   {
      if( weapon->value[4] > 0 )
          unload_message( ch, weapon );
      load_weapon( ch, weapon, ammo );
   }
   else if( weapon->item_type == ITEM_GRENADE_LAUNCHER ) 
   {
      act( AT_ACTION, "$n loads $p in $P.", ch, ammo, weapon, TO_ROOM );
      act( AT_ACTION, "You load $p in $P.", ch, ammo, weapon, TO_CHAR );
      obj_from_obj( ammo );
      obj_to_obj( ammo, weapon );
   }
   learn_from_success( ch, gsn_speedload );
   return TRUE;
}

sh_int get_ammo_type( OBJ_DATA *weapon )
{
    if( weapon->value[3] < 0 || weapon->value[3] >= top_weapon )
        return -1;
    switch( weapons_table[weapon->value[3]]->type )
    {
    default: return -1;
    case FWEAPON_AXE:
    case FWEAPON_BLADE:
    case FWEAPON_LIGHTSABER:
    case FWEAPON_WHIP:
    case FWEAPON_BLUDGEON:
    case FWEAPON_SWORD:
    case FWEAPON_SPEAR:
      return ITEM_BATTERY;
    case FWEAPON_BLASTER:
      return ITEM_AMMO;
    case FWEAPON_SLUGTHROWER:
      return ITEM_SLUGAMMO;
   case FWEAPON_FLAMETHROWER:
      return ITEM_FUELCELL;
   case FWEAPON_BOWCASTER:
      return ITEM_BOLT;
   case FWEAPON_FLECHETTE:
      return ITEM_FLECHETTE;
   }
   return -1;
}


bool race_restricted( int race, int wearloc )
{
   if( race < 0 || race >= top_race )
       return FALSE;   
   if( IS_SET( race_table[race]->wearlocs, wearloc ) )
       return TRUE;
   return FALSE;
}

bool is_droid( CHAR_DATA *ch )
{
   if( IS_SET( race_table[ch->race]->flags, RACE_MECHANICAL) )
       return TRUE;
 
   if( IS_NPC(ch) && IS_SET( ch->act, ACT_DROID ) )
       return TRUE;
   return FALSE;
}

