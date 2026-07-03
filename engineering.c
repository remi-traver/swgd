/***************************************************************************

Star Wars Life 3.0a
Engineering Skills Module

For credits see 'help credits' in game.

(c) FRPG3100 Ltd; 2000, 2001, 2002
All Rights Reserved

****************************************************************************/

#include <math.h> 
#include <sys/types.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "mud.h"

extern int      top_affect;

/* from db.c */
extern int      top_schematic;
void save_schematics( );

/* from combat.c */
void unload_component( COMPONENT_DATA *component );

/* Local functions */
void condense_apply_types( OBJ_DATA *obj );
void transfer_affectlist( CAFFECT *affect, OBJ_DATA *obj, CHAR_DATA *ch, int level );
void transfer_affects( OBJ_DATA *first, OBJ_DATA *new );
OBJECT_SCHEMATIC *get_schematic( char *name );
OBJECT_SCHEMATIC *get_schematic_by_sn( int sn );
OBJECT_SCHEMATIC *get_schematic( char *name );
void crafting_skill_xp( CHAR_DATA *ch, int sn );
sh_int get_crafting_sn( sh_int ssn );
sh_int get_weapon_crafting_sn( sh_int weapon_type );
sh_int get_juryrig_sn( sh_int sn );
void free_component_list( COMPONENT_LIST *component_list );
void abort_creation( COMPONENT_LIST *component_list, CHAR_DATA *ch);
void release_components( COMPONENT_LIST *component_list, CHAR_DATA *ch );
bool is_juryrigged( sh_int sn );
void assemble_item( COMPONENT_LIST *component_list, CHAR_DATA *ch );
bool assemble_components( COMPONENT_LIST *component_list, CHAR_DATA *ch, COMPONENT_DATA *test_components[MAX_COMPONENT], sh_int top_component );
void craft( CHAR_DATA *ch, char *argument );
void splash_weapon_menu( CHAR_DATA *ch );
void splash_schematic_menu( CHAR_DATA *ch );
void splash_component_list( COMPONENT_LIST *component_list, COMPONENT_DATA *test_components[MAX_COMPONENT], sh_int top_component, CHAR_DATA *ch );
void splash_chosen_components( COMPONENT_LIST *component_list, CHAR_DATA *ch );
void splash_crafting_menu( CHAR_DATA *ch );
bool check_components( COMPONENT_LIST *component_list, COMPONENT_DATA *test_components[MAX_COMPONENT], sh_int top_component, CHAR_DATA *ch );
bool is_valid_component( COMPONENT_LIST *component_list, COMPONENT_DATA *test_components[MAX_COMPONENT], sh_int top_component, OBJ_DATA *obj );
void add_component_list( COMPONENT_LIST *component_list, COMPONENT_DATA *component, OBJ_DATA *obj );
void remove_component_list( COMPONENT_LIST *component_list, sh_int sn, CHAR_DATA *ch );
void show_weapon_components( WEAPON_DATA *weapon, CHAR_DATA *ch );
void show_schematic_components( OBJ_SCHEMATIC *schematic, CHAR_DATA *ch );
void send_divider( CHAR_DATA *ch );
void show_component_data( COMPONENT_DATA *components[MAX_COMPONENT], sh_int top_component, CHAR_DATA *ch );
void showaffect_schematic( CHAR_DATA *ch, CAFFECT *paf );
void add_workspace_components( COMPONENT_LIST *component_list, CHAR_DATA *ch, COMPONENT_DATA *test_components[MAX_COMPONENT], sh_int top_component, OBJ_DATA *workspace );

void do_makespice( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    char buf[MAX_STRING_LENGTH];
    int chance;
    OBJ_DATA *obj;
        
    switch( ch->substate )
    { 
    	default:
    	        strcpy( arg, argument );
    	        
    	        if ( arg[0] == '\0' )
                {
                  send_to_char( "&RFrom what?\n\r&w", ch);
                  return;   
                }
    	        
    	        if ( !IS_SET( ch->in_room->room_flags, ROOM_REFINERY ) )
                {
                   send_to_char( "&RYou need to be in a refinery to create drugs from spice.\n\r", ch);
                   return;
                }
                
                if ( ms_find_obj(ch) )
                      return;
                
                if ( ( obj = get_obj_carry( ch, arg ) ) == NULL )
                {
                        send_to_char( "&RYou do not have that item.\n\r&w", ch );
                        return;
                }                                                            
                
                if ( obj->item_type != ITEM_RAWSPICE )
                {
                       send_to_char( "&RYou can't make a drug out of that\n\r&w",ch);
                       return;
                }
                
    	        chance = get_skill_percent(ch, gsn_spice_refining);
                if( chance == 0 )
                {
                    send_to_char("You do not have the requisite knowledge to refine drugs.\n\r", ch );
                    return;
                }

                if ( number_percent( ) < chance )
    		{
    		   send_to_char( "&GYou begin the long process of refining spice into a drug.\n\r", ch);
    		   act( AT_PLAIN, "$n begins working on something.", ch,
		        NULL, argument , TO_ROOM );
                   if(IS_IMMORTAL(ch))
                   add_timer( ch, TIMER_DO_FUN, 1 , do_makespice, 1);
		   else
		   add_timer ( ch , TIMER_DO_FUN , 10 , do_makespice , 1 );
    		   ch->dest_buf = str_dup(arg);
    		   return;
	        }
	        send_to_char("&RYou can't figure out what to do with the stuff.\n\r",ch);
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
    	        send_to_char("&RYou are distracted and are unable to finish your work.\n\r&w", ch);
    	        return;
    }
    
    ch->substate = SUB_NONE;
    
    if ( ( obj = get_obj_carry( ch, arg ) ) == NULL )
    {
           send_to_char( "You seem to have lost your spice!\n\r", ch );
           return;
    }                                                            
    if ( obj->item_type != ITEM_RAWSPICE )
    {
          send_to_char( "&RYou get your tools mixed up and can't finish your work.\n\r&w",ch);
          return;
    }
    
    chance = get_skill_percent(ch, gsn_spice_refining);
    separate_obj( obj );
    obj->value[1] = UMAX(10, obj->value[1] - (chance/100)+1);
    strcpy( buf, obj->name );
    STRFREE( obj->name );
    strcat( buf, " drug spice" );
    obj->name = STRALLOC( stripclr( buf ) );
    strcpy( buf, "a drug made from " );
    strcat( buf, obj->short_descr );   
    STRFREE( obj->short_descr );
    obj->short_descr = STRALLOC( buf ); 
    strcat( buf, " was foolishly left lying around here." );
    STRFREE( obj->description );
    obj->description = STRALLOC( buf ); 
    obj->item_type = ITEM_SPICE;
    
    send_to_char( "&GYou finish your work.\n\r", ch);
    act( AT_PLAIN, "$n finishes $s work.", ch,
         NULL, argument , TO_ROOM );
    
    obj->cost += obj->value[1]*10;
    learn_from_success( ch, gsn_spice_refining );
    	
}

void do_gemcutting( CHAR_DATA *ch, char *argument )
{
   int chance, cap;
   bool checktool, checkoven, checkitem;
   OBJ_DATA *obj;
   char buf[MAX_STRING_LENGTH], buf2[MAX_STRING_LENGTH];

   checktool = FALSE;
   checkoven = FALSE;
   checkitem = FALSE;
   if(IS_NPC(ch))
   {
      send_to_char("And just what do you think your doing?.\n\r", ch );
      return;
   }

   switch(ch->substate)
   {
   default:
   if (!IS_SET(ch->in_room->room_flags, ROOM_FACTORY))
   {
      send_to_char("&RYou need to be in a factory or workshop to do that.&w\n\r", ch );
      return;
   }
   for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
   {
      if (obj->item_type == ITEM_TOOLKIT)
         checktool = TRUE;
      if (obj->item_type == ITEM_OVEN)
         checkoven = TRUE;
   }
   if (!checktool)
   {
      send_to_char("&RYou need a toolkit to cut the gem.&w\n\r", ch );
      return;
   }
   if (!checkoven)
   {
      send_to_char("&RAn oven is required to temper the cut gem.&w\n\r", ch );
      return;
   }
   if ( ( obj = get_obj_carry( ch, argument ) ) == NULL )
   {
      send_to_char("&RYou do not have that item.&w\n\r", ch );
      return;
   }
   else
   {
   if (obj->item_type != ITEM_CRYSTAL)
   {
      send_to_char("&RTry choosing a gem to cut perhaps?&w\n\r", ch );
      return;
   }
 
   if (obj->value[1] != 0)
   {
      send_to_char("&RThat gem has already been cut.&w\n\r", ch );
      return;
   }

   }
   chance = get_skill_percent(ch, gsn_gemcutting);
   if(ch->subclass == SUBCLASS_TAILOR)
       chance += 10;
   if (number_percent() < chance)
   {
      send_to_char( "&GYou take your materials and begin the long process of cutting a gem.\n\r", ch);
      act( AT_PLAIN, "$n takes $s tools and an oven, and begins to work over a gem.", ch, NULL, argument , TO_ROOM );
      if(IS_IMMORTAL(ch))
      add_timer(ch, TIMER_DO_FUN, 1, do_gemcutting, 1);
      else if (ch->subclass == SUBCLASS_QUICKWORK )
      add_timer ( ch , TIMER_DO_FUN , 7 , do_gemcutting , 1 );
      else if(ch->subclass == SUBCLASS_TAILOR)
      add_timer ( ch, TIMER_DO_FUN, 27  ,  do_gemcutting, 1 );
	else
      add_timer ( ch , TIMER_DO_FUN , 30 , do_gemcutting , 1 );
                   ch->dest_buf   = str_dup(argument);
                   return;
   }
   else
   {
      send_to_char( "&RYou can't figure out where to start...&w\n\r", ch );
      return;
   }
   case 1:
   checktool = FALSE;
   checkoven = FALSE;
   for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
   {
      if(obj->item_type == ITEM_TOOLKIT)
         checktool = TRUE;
      if(obj->item_type == ITEM_OVEN)
         checkoven = TRUE;
   }
   cap = 65;
   if(ch->subclass == SUBCLASS_TAILOR)
      cap += 10;
   if( knows_skill( ch, gsn_improved_concentration ) )
   {
      cap += 10;
      chance += 50;
   }
   chance = get_skill_percent(ch, gsn_gemcutting);
   chance = UMIN(chance, cap);

   /* Let's give them a pure luck chance to do it better */
   chance += number_range( 1, get_curr_lck(ch) );
   if ( ( obj = get_obj_carry( ch, ch->dest_buf ) ) == NULL )
   {
      send_to_char("&RYou do not have that item.&w\n\r", ch );
      DISPOSE(ch->dest_buf);
      return;
   }
   if (obj->item_type != ITEM_CRYSTAL)
   {
      send_to_char("&RTry choosing a gem to cut perhaps?&w\n\r", ch );
      DISPOSE(ch->dest_buf);
      return;
   }
 
   if (obj->value[1] != 0)
   {
      send_to_char("&RThat gem has already been cut.&w\n\r", ch );
      DISPOSE(ch->dest_buf);
      return;
   }
 
   if ( number_percent( ) > chance  || ( !checktool ) || ( !checkoven )   )
   {
       send_to_char( "&RAs you are about to finish, your chisel slips and renders the gem useless\n\r", ch);
       separate_obj(obj);
       sprintf( buf, "A useless %s", obj->short_descr );
       STRFREE( obj->short_descr);
       obj->short_descr = STRALLOC(buf);
       sprintf( buf2, "useless %s", obj->name );
       STRFREE( obj->name );
       obj->name = STRALLOC( buf2 );
       obj->value[0] = 0;
       obj->value[1] = 1;
       obj->cost = 0;
       learn_from_failure( ch, gsn_gemcutting);
       return;
    }
    send_to_char("You successfully cut the gem as to double it's effectivness\n\r", ch);

    separate_obj(obj);

    sprintf( buf, "A perfectly cut %s", obj->short_descr );
    STRFREE( obj->short_descr );
    obj->short_descr = STRALLOC (buf);
    sprintf( buf2, "perfect %s", obj->name );
    STRFREE( obj->name );
    obj->name = STRALLOC(buf2);
    obj->value[0] = obj->value[0] * 2;
    obj->value[1] = 1;
    obj->cost    *= 2;
    learn_from_success(ch, gsn_gemcutting);
    DISPOSE(ch->dest_buf);
    return;

    case SUB_TIMER_DO_ABORT:
        DISPOSE( ch->dest_buf );
        ch->substate = SUB_NONE;
        send_to_char("&RYou are interupted and fail to finish your work.\n\r", ch);
        return;
    }
}

void do_scrapattack( CHAR_DATA *ch, char *argument )
{
    CHAR_DATA *victim;
    sh_int dameq;
    OBJ_DATA *damobj;

    if ( IS_NPC(ch) && IS_AFFECTED( ch, AFF_CHARM ) )
    {
	send_to_char( "Not while charmed!\n\r", ch );
	return;
    }

    if ( ( victim = who_fighting( ch ) ) == NULL )
    {
	send_to_char( "You aren't fighting anyone.\n\r", ch );
	return;
    }

    WAIT_STATE( ch, skill_table[gsn_scrapattack]->beats );
    if ( IS_NPC(ch) || number_percent( ) < get_skill_percent(ch, gsn_scrapattack ) )
    {
	send_to_char( "You focus on damaging your foe's equipment...\n\r", ch );
	learn_from_success( ch, gsn_scrapattack );
	global_retcode = damage( ch, victim, number_range( 1, ch->skill_level[ENGINEERING_ABILITY] ), gsn_scrapattack );
   dameq  = number_range(WEAR_LIGHT, WEAR_EYES);
	damobj = get_eq_char(victim, dameq);
	if ( damobj )
	{
	     set_cur_obj(damobj);
	     damage_obj(damobj);
	}
   dameq  = number_range(WEAR_LIGHT, WEAR_EYES);
	damobj = get_eq_char(victim, dameq);
	if ( damobj )
	{
	     set_cur_obj(damobj);
	     damage_obj(damobj);
	}
      dameq  = number_range(WEAR_LIGHT, WEAR_EYES);
	damobj = get_eq_char(victim, dameq);
	if ( damobj )
	{
	     set_cur_obj(damobj);
	     damage_obj(damobj);
	}
    }
    else
    {
	send_to_char( "You are unable to damage your foe's equipment...\n\r", ch );
	learn_from_failure( ch, gsn_scrapattack );
	global_retcode = damage( ch, victim, 0, gsn_kick );
    }
    return;
}
	
void do_repairitem( CHAR_DATA *ch, char *argument)
{
   int chance;
   bool checktool, checkoven, checkneedle, checkitem;
   OBJ_DATA *obj;
   checktool = FALSE;
   checkoven = FALSE;
   checkneedle = FALSE;
   checkitem = FALSE;

   if(IS_NPC(ch))
   {
      send_to_char("And just what do you think your doing?.\n\r", ch );
      return;
   }

   switch(ch->substate)
   {
   default:
   if (!IS_SET(ch->in_room->room_flags, ROOM_FACTORY))
   {
      send_to_char("&RYou need to be in a factory or workshop to do that.&w\n\r", ch );
      return;
   }
   for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
   {
      if (obj->item_type == ITEM_TOOLKIT)
         checktool = TRUE;
      if (obj->item_type == ITEM_OVEN)
         checkoven = TRUE;
      if (obj->item_type == ITEM_THREAD)
         checkneedle = TRUE;
   }
   if (!checktool)
   {
      send_to_char("&RYou need a toolkit to bend items back into shape.&w\n\r", ch );
      return;
   }
   if (!checkoven)
   {
      send_to_char("&RYou might need an oven to remelt the item.&w\n\r", ch );
      return;
   }
   if (!checkneedle)
   {
      send_to_char("&RHow do you expect to put it back together without thread?&w\n\r", ch );
      return;
   }
   if ( ( obj = get_obj_carry( ch, argument ) ) == NULL )
   {
      send_to_char("&RYou do not have that item.&w\n\r", ch );
      return;
   }
   else
   {
      if(!(obj->item_type == ITEM_WEAPON ||
           obj->item_type == ITEM_ARMOR || obj->item_type == ITEM_CARMOR))
      {
         send_to_char("&RYou only know how to repair weapons and armor.&w\n\r", ch );
         return;
      }
   }
   chance = get_skill_percent(ch, gsn_repairitem);
   if (number_percent() < chance)
   {
      send_to_char( "&GYou begin the long process repairing an item.\n\r", ch);
      act( AT_PLAIN, "$n takes $s tools, a small oven, and some thread and begins to repair something.", ch, NULL, argument , TO_ROOM );
      if(IS_IMMORTAL(ch))
       add_timer(ch , TIMER_DO_FUN, 1, do_repairitem, 1);
	else   if (ch->subclass == SUBCLASS_QUICKWORK )
      add_timer ( ch , TIMER_DO_FUN , 3 , do_repairitem , 1 );
	else
      add_timer ( ch , TIMER_DO_FUN , 12 , do_repairitem , 1 );
                   ch->dest_buf   = str_dup(argument);
                   return;
   }
   else
   {
      send_to_char( "&RYou can't figure out the problem.&w\n\r", ch );
      return;
   }
   case 1:
   checktool = FALSE;
   checkoven = FALSE;
   checkneedle = FALSE;
   for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
   {
      if(obj->item_type == ITEM_TOOLKIT)
         checktool = TRUE;
      if(obj->item_type == ITEM_OVEN)
         checkoven = TRUE;
      if(obj->item_type == ITEM_THREAD)
         checkneedle = TRUE;
   }
   chance = get_skill_percent(ch, gsn_repairitem);
   chance = UMIN(chance, 95);
   if ( ( obj = get_obj_carry( ch, ch->dest_buf ) ) == NULL )
   {
      send_to_char("&RYou do not have that item.&w\n\r", ch );
      DISPOSE(ch->dest_buf);
      return;
   }
   if ( number_percent( ) > chance*2  || ( !checktool ) || ( !checkoven )  || ( !checkneedle ) )
   {
       send_to_char( "&RYou finish putting the item back together\n\r", ch);
       send_to_char( "&RYou reexamine the schematics you wrote.\n\r", ch);
       send_to_char( "&RAnd find several errors damaging the item.\n\r", ch);
       damage_obj(obj);
       learn_from_failure( ch, gsn_repairitem);
       return;
    }
    send_to_char("You successfully put the item back together.\n\r", ch);
    switch ( obj->item_type )
    {
      default:
        send_to_char( "???\n\r", ch);
        break;
      case ITEM_CARMOR:
      case ITEM_ARMOR:
        obj->value[0] = obj->value[1];
        break;
      case ITEM_WEAPON:
        obj->value[0] = INIT_WEAPON_CONDITION;
        break;
    }
    learn_from_success(ch, gsn_repairitem);
    oprog_repair_trigger(ch, obj);
    DISPOSE(ch->dest_buf);
    return;

    case SUB_TIMER_DO_ABORT:
        DISPOSE( ch->dest_buf );
        ch->substate = SUB_NONE;
        send_to_char("&RYou are interupted and fail to finish your work.\n\r", ch);
        return;
    }
}

void do_embed_comlink( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    int level, chance;
    bool checksew, checkcom, checkarm;
    OBJ_DATA *obj;
    OBJ_DATA *material;
    OBJ_DATA *comlink;

    argument = one_argument( argument, arg );
    strcpy( arg2 , argument );

    switch( ch->substate )
    {
        default:

                if ( arg2[0] == '\0' )
                {
                  send_to_char( "&RUsage: embed_comlink <obj> <obj>\n\r&w", ch);
                  return;
                }

                checksew = FALSE;
                checkarm = FALSE;
                checkcom = FALSE;

                if ( !IS_SET( ch->in_room->room_flags, ROOM_FACTORY ) )
                {
                   send_to_char( "&RYou need to be in a factory or workshop to do that.\n\r", ch);
                   return;
                }
                if ( ( comlink = get_obj_carry( ch, arg ) ) == NULL )
                {
                     send_to_char("&RYou do not have that item.&w\n\r", ch );
                     return;
                }
                if ( ( material = get_obj_carry( ch, arg2 ) ) == NULL )
                {
                     send_to_char("&RYou do not have that item.&w\n\r", ch );
                     return;
                }
                if(comlink->item_type == ITEM_COMLINK || material->item_type == ITEM_COMLINK )
                   checkcom = TRUE;
                if(comlink->item_type == ITEM_ARMOR || material->item_type == ITEM_ARMOR )
                   checkarm = TRUE;
  
                for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
                {
                  if (obj->item_type == ITEM_THREAD)
                    checksew = TRUE;
                }

                if ( !checkcom && checkarm)
                {
                   send_to_char( "&RBoth a comlink and armor are required.\n\r", ch);
                   return;
                }
                if( !checkarm && checkcom )
                {
                    send_to_char( "&RBoth a comlink and armor are required.\n\r", ch);
                    return;
                }
                if( !checkcom )
                {
                    send_to_char( "&ROne of the objects must be a comlink.\n\r", ch);
                    return;
                }
                if( !checkarm )
                {
                    send_to_char( "&ROne of the objects must be a piece of armor.\n\r", ch);
                    return;
                }
                if ( !checksew )
                {
                   send_to_char( "&RYou need a needle and some thread.\n\r", ch);
                   return;
                }

                chance = get_skill_percent(ch, gsn_embed_comlink);
                if ( number_percent( ) < chance )
                {
                   send_to_char( "&GYou begin the long process of embedding a comlink.\n\r", ch);
                   act( AT_PLAIN, "$n takes $s a sewing kit and begins to work.", ch,
                        NULL, argument , TO_ROOM );
                   if(IS_IMMORTAL(ch))
                   add_timer(ch, TIMER_DO_FUN, 1, do_embed_comlink, 1);
                   else if (ch->subclass == SUBCLASS_QUICKWORK )
                   add_timer ( ch , TIMER_DO_FUN , 2 , do_embed_comlink , 1 );
                        else
                   add_timer ( ch , TIMER_DO_FUN , 5 , do_embed_comlink , 1 );
                   ch->dest_buf = str_dup(arg);
                   ch->dest_buf_2 = str_dup(arg2);
                   return;
                }
                send_to_char("&RYou can't figure out what to do.\n\r",ch);
                return;

        case 1:
                if ( !ch->dest_buf )
                     return;
                if ( !ch->dest_buf_2 )
                     return;
                strcpy(arg, ch->dest_buf);
                DISPOSE( ch->dest_buf);
                strcpy(arg2, ch->dest_buf_2);
                DISPOSE( ch->dest_buf_2);
                break;

        case SUB_TIMER_DO_ABORT:
                DISPOSE( ch->dest_buf );
                DISPOSE( ch->dest_buf_2 );
                ch->substate = SUB_NONE;
                send_to_char("&RYou are interupted and fail to finish your work.\n\r", ch);
                return;
    }

    ch->substate = SUB_NONE;

    level = get_skill_percent(ch, gsn_embed_comlink);

    checksew = FALSE;
    checkarm = FALSE;
    checkcom = FALSE;

    comlink = get_obj_carry( ch, arg );
    material = get_obj_carry( ch, arg2 );
    if(comlink != NULL && material != NULL)
    {
        if(comlink->item_type == ITEM_COMLINK)
            checkcom = TRUE;
        if(material->item_type == ITEM_ARMOR )
            checkarm = TRUE;
        /* See if they are reversed. If they are don't bother checking again. */
        if(material->item_type == ITEM_COMLINK && !checkcom )
        {
           checkcom = TRUE;
           /* Do an object swap. */
           obj = material;
           material = comlink;
           comlink = obj; 
           if(material->item_type == ITEM_ARMOR )
              checkarm = TRUE;
        }   
    }   
    for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
    {
       if (obj->item_type == ITEM_THREAD)
          checksew = TRUE;
    }

    chance = level;

    if( checkcom )
    {
       separate_obj( comlink );
       obj_from_char( comlink );
    }
    if( checkarm )
    { 
       separate_obj( material );
       obj_from_char( material );
    }
    if ( number_percent( ) > chance  || ( !checkarm ) || ( !checksew ) || ( !checkcom )  )
    {
       send_to_char( "&RYou double check over your work.\n\r", ch);
       send_to_char( "&RThe seams weren't perfect, and the comlink wiring is useless.\n\r", ch);
       send_to_char( "&RThe comlink shreds drop to the floor and the armor takes a beating.\n\r", ch);
       if ( checkarm )
       {
          material = obj_to_char( material, ch );
          damage_obj( material );
       }
       if(checkcom)
          extract_obj( comlink );
       learn_from_failure( ch, gsn_embed_comlink );
       return;
    }
    obj = material;
    obj->item_type = ITEM_CARMOR;
    obj = obj_to_char( obj, ch );
    transfer_affects( comlink, obj );
    comlink = obj_to_obj(comlink, obj);
    obj->cost += comlink->cost;
    send_to_char( "&GYou finish embedding the comlink.&w\n\r", ch);
    act( AT_PLAIN, "$n finishes installing a comlink.", ch,
         NULL, argument , TO_ROOM );
    learn_from_success( ch, gsn_embed_comlink );
}

/* Modification of first aid to work for droids specifically only. */
void do_repair_droid( CHAR_DATA *ch, char *argument )
{
   OBJ_DATA   *medpac;
   CHAR_DATA  *victim;
   int         heal;
   char        buf[MAX_STRING_LENGTH];
   int         healm;
   int         percent, xp;

   if(ch->position == POS_FIGHTING && ch->subclass != SUBCLASS_PARAMEDIC)
   {
      send_to_char("You aren't trained being quick in combat.\n\r", ch);
      return;
   }

   medpac = get_eq_char( ch, WEAR_HOLD );
   if ( !medpac || medpac->item_type != ITEM_REPAIRKIT )
   {
         send_to_char( "You need to be holding a repairkit.\n\r",ch );
         return;
   }

   if ( medpac->value[0] <= 0 )
   {
         send_to_char( "Your repairkit seems to be empty.\n\r",ch );
         return;
   }

   if ( argument[0] == '\0' )
      victim = ch;
   else
      victim = get_char_room( ch, argument );
   if ( !victim )
   {
       ch_printf( ch, "I don't see any %s here...\n\r" , argument );
       return;
   }

   if( !IS_DROID( victim ) )
   {
      ch_printf( ch, "They don't seem to be needing of any repairs.\n\r" );
      return;
   }

   heal = medpac->value[1] * 10;

   percent = get_skill_percent(ch, gsn_droid_repair);

   if( number_percent() > percent)
   {
       send_to_char("You can't seem to find the correct tools.\n\r", ch);
       WAIT_STATE(ch, PULSE_PER_SECOND);
       learn_from_failure(ch, gsn_droid_repair);
       return;
   }
   if ( victim == ch )
   {
       ch_printf( ch, "You repair your imperfections.\n\r");
       sprintf( buf , "$n uses %s to help repair $s circuits." , medpac->short_descr );
       act( AT_ACTION, buf, ch, NULL, victim, TO_ROOM );
   }
   else
   {
       sprintf( buf , "You attempt to correct $N's circuitry." );
       act( AT_ACTION, buf, ch, NULL, victim, TO_CHAR );
       sprintf( buf , "$n uses %s to help repair $N's circuitry." , medpac->short_descr );
       act( AT_ACTION, buf, ch, NULL, victim, TO_NOTVICT );
       sprintf( buf , "$n uses %s to help repair your circuitry." , medpac->short_descr );
       act( AT_ACTION, buf, ch, NULL, victim, TO_VICT );
   }

   --medpac->value[0];
   victim->hit += URANGE ( 0, heal , victim->max_hit - victim->hit );
   healm = heal * 2;
   victim->move += URANGE ( 0, healm , victim->max_move - victim->move );
   WAIT_STATE(ch, PULSE_VIOLENCE); /* so they don't heal in 1 round. */
   learn_from_success( ch , gsn_droid_repair );
}

/* For advanced item crafting from components and such */
void transfer_affects( OBJ_DATA *first, OBJ_DATA *new )
{
   AFFECT_DATA *paf;
   AFFECT_DATA *paf2;
   
   for( paf = first->first_affect; paf; paf = paf->next )
   {
      paf2 = NULL;
      CREATE( paf2, AFFECT_DATA, 1 );
      paf2->type      = -1;
      paf2->duration  = -1;
      paf2->location  = paf->location;
      paf2->modifier  = paf->modifier;
      paf2->bitvector = 0;
      paf2->next      = NULL;
      LINK( paf2, new->first_affect, new->last_affect, next, prev );
      top_affect++;
   }
   for( paf = first->pIndexData->first_affect; paf; paf = paf->next )
   {
      paf2 = NULL;
      CREATE( paf2, AFFECT_DATA, 1 );
      paf2->type      = -1;
      paf2->duration  = -1;
      paf2->location  = paf->location;
      paf2->modifier  = paf->modifier;
      paf2->bitvector = 0;
      paf2->next      = NULL;
      LINK( paf2, new->first_affect, new->last_affect, next, prev );
      top_affect++;
  }
}

void transfer_affectlist( CAFFECT *affect, OBJ_DATA *obj, CHAR_DATA *ch, int level )
{
   CAFFECT *paf;
   AFFECT_DATA *paf2;

   for( paf = affect; paf; paf = paf->next )
   {
      paf2 = NULL;
      CREATE( paf2, AFFECT_DATA, 1 );
      paf2->type      = -1;
      paf2->duration  = -1;
      paf2->location  = paf->location;
      if( paf2->location == APPLY_WEAPONSPELL
      ||  paf2->location == APPLY_WEARSPELL
      ||  paf2->location == APPLY_REMOVESPELL 
      ||  paf2->location == APPLY_STRIPSN 
      ||  paf2->location == APPLY_ITEM_SKILL )
         paf2->modifier = slot_lookup( atoi(paf->modifier ) );
      else if ( paf->location >= APPLY_AFFECT && paf->location < APPLY_WEAPONSPELL )
         paf2->modifier = atoi( paf->modifier );
      else
         paf2->modifier = dice_parse( ch, level, paf->modifier );
      paf2->bitvector = 0;
      paf2->next      = NULL;
      LINK( paf2, obj->first_affect, obj->last_affect, next, prev );
      top_affect++;
   }
}

/* consolidate like affects on an object */
void condense_apply_types( OBJ_DATA *obj )
{
   int apply_types[MAX_APPLY_TYPE];
   int x;
   AFFECT_DATA *paf, *paf2;

   /* Initialize */    
   for( x = 0; x < MAX_APPLY_TYPE; x++ )
      apply_types[x] = 0;

   /* Find all the modifiers and dispose of them. */
   for( paf = obj->first_affect; paf; paf = paf2 )
   {
      paf2 = paf->next;
      switch( paf->location )
      {
      /* Ignore the locations that won't stack */
      case APPLY_WEARSPELL:
      case APPLY_REMOVESPELL:
      case APPLY_WEAPONSPELL:
      case APPLY_STRIPSN:
      case APPLY_ITEM_SKILL:
         break;
      /* These ones act a bit differently. */
      case APPLY_RESISTANT:
      case APPLY_IMMUNE:
      case APPLY_SUSCEPTIBLE:
         SET_BIT( apply_types[paf->location], paf->modifier );
         UNLINK( paf, obj->first_affect, obj->last_affect, next, prev );
         DISPOSE( paf );
         --top_affect;
         break;
      default:
      /* Easily stacked */
         apply_types[paf->location] += paf->modifier;
         UNLINK( paf, obj->first_affect, obj->last_affect, next, prev );
         DISPOSE( paf );
         --top_affect;
         break;
      }
   }

   if( apply_types[APPLY_IMMUNE] != 0 )
   {
      for( x = 0; x <= 32; x++ )
      {
         if( IS_SET( apply_types[APPLY_IMMUNE], ( 1 << x ) ) )
         {
            /* Let immunities take precedence */
            REMOVE_BIT( apply_types[APPLY_RESISTANT], ( 1 << x ) );
            REMOVE_BIT( apply_types[APPLY_SUSCEPTIBLE], ( 1 << x ) );
         }
      }
   }
   if( apply_types[APPLY_SUSCEPTIBLE] != 0 ) 
   {
      for( x = 0; x < 32; x++ )
      {
         if( IS_SET( apply_types[APPLY_SUSCEPTIBLE], ( 1 << x ) ) )
         {
            if( IS_SET( apply_types[APPLY_RESISTANT], ( 1 << x ) ) )
            {
               /* Cancel out duplicates in resistance and susceptabilities. */
               REMOVE_BIT( apply_types[APPLY_RESISTANT], ( 1 << x ) );
               REMOVE_BIT( apply_types[APPLY_SUSCEPTIBLE], ( 1 << x ) );
            }
         }
      }
   }        
   /* Rewrite the list */
   for( x = 0; x < MAX_APPLY_TYPE; x++ )
   {
      if( apply_types[x] != 0 )
      {
         paf2 = NULL;
         CREATE( paf2, AFFECT_DATA, 1 );
         paf2->type      = -1;
         paf2->duration  = -1;
         paf2->location  = x;
         paf2->modifier  = apply_types[x];
         paf2->bitvector = 0;
         paf2->next      = NULL;
         LINK( paf2, obj->first_affect, obj->last_affect, next, prev );
         top_affect++;
      }
   }
}

/* To handle crafting skills xp */
void crafting_skill_xp( CHAR_DATA *ch, int sn )
{
   int xp, guild, level, cap;
   char buf[MAX_STRING_LENGTH];

   if( IS_NPC(ch ) )
      return;

   if( !IS_VALID_SN( sn ) )
   {
      bug( "%d sent to generic skill xp, invalid SN.", sn );
      return;
   }

   level = skill_table[sn]->min_level;
   level = UMAX( 1, level );
   guild = skill_table[sn]->guild;
   cap = UMAX( 500, (exp_level(ch->skill_level[guild]+1) - exp_level(ch->skill_level[guild])) );
   xp = level*LV_MOD;
   xp = UMIN( xp, cap );
   gain_exp( ch, xp, guild );
   sprintf( buf, "You gain %d %s experience.\n\r", xp, ability_name[guild] );
   ch_printf( ch, buf );
   return;
}

/* The universal weapons crafting function, HURRAH!
 * This function will serve as a handler for all weapons
 * crafting. All the other make style commands are now
 * obsolete.
 * -Lajos
 */
void do_craft_weapon( CHAR_DATA *ch, char *argument )
{
    char buf[MAX_STRING_LENGTH];
    int chance, sn;
    bool found_weapon = FALSE;
    char arg2[MAX_STRING_LENGTH];
    WEAPON_DATA *weapon;
    COMPONENT_LIST *component_list;

    if( IS_NPC(ch) )
        return;

    switch( ch->substate )
    { 
    	default:
           argument = one_argument( argument, arg2 );

           if( arg2 && arg2[0] != '\0' )
           {
             if( is_number( arg2 ) )
             {
                if( (weapon = get_weapon_by_sn( atoi(arg2) )) != NULL )
                   found_weapon = TRUE;
                else
                   found_weapon = FALSE;
             }
             else if( (weapon = get_weapon( arg2 )) != NULL)
                found_weapon = TRUE;
             else
                found_weapon = FALSE;
           }
    	        
    	   if ( arg2[0] == '\0' || argument[0] == '\0' )
           {
              send_to_char( "&RUsage: craft_weapon <type> <name>\n\r&w", ch);
              return;   
           }
           if( !found_weapon )
           {
              send_to_char( "You need to select a weapon to craft.\n\r", ch );
              return;
           }
           if( !IS_SET( weapon->flags, WEAPON_CRAFTABLE ) )
           {
              send_to_char( "The weapon you are trying to create is not craftable.\n\r", ch );
              return;
           }
           if( !IS_NPC(ch) && IS_SET( weapon->flags, WEAPON_WEAPONSMITH ) && ch->subclass != SUBCLASS_WEAPONSMITH ) 
           {
              send_to_char( "Only a weaponsmith could possibly craft that.\n\r", ch );
              return;
           }
           sn = get_weapon_crafting_sn( weapon->sn );
           if( sn == -1 )
           {
               send_to_char( "There is no skill available to craft that.\n\r", ch );
               return;
           }
           if( !IS_NPC(ch) && !knows_skill( ch, sn ) )
           {
               send_to_char( "You do not have the skill to craft that.\n\r", ch );
               return;
           }     
           if( sn == gsn_lightsaber_crafting || sn == gsn_doublelightsaber_crafting ) 
           {
              if ( !IS_NPC(ch) && !IS_SET( ch->in_room->room_flags, ROOM_SILENCE ) && ch->subclass != SUBCLASS_JURYRIGGER )
              {
                 send_to_char( "&RYou need to be in a quiet peaceful place to craft a lightsaber.\n\r", ch);
                 return;
              }
           }
           else
           {
              if( !IS_NPC(ch) && !IS_SET( ch->in_room->room_flags, ROOM_FACTORY ) && ch->subclass != SUBCLASS_JURYRIGGER )
              {
                 ch_printf( ch, "&RYou need to be in an environment with tools to craft a %s.\n\r", weapon->name );
                 return;
              } 
           }

           CREATE( component_list, COMPONENT_LIST, 1 );
           component_list->gsn  = sn;
           component_list->type = WEAPON_LIST;
           component_list->sn   = weapon->sn;
           strcpy( component_list->name, argument );
           smash_tilde( component_list->name );

           if( !assemble_components( component_list, ch, weapon->components, weapon->top_component ) )
           {
               abort_creation( component_list, ch );
               return;
           }

    	   chance = get_skill_percent(ch, sn);

           if ( number_percent( ) < chance )
           {    	
              sprintf( buf, "You begin to craft a %s", weapon->name );
              act( AT_PLAIN, buf, ch, NULL, NULL, TO_CHAR );
              sprintf( buf, "$n begins the long process of crafting a %s.", weapon->name );
              act( AT_PLAIN, buf, ch, NULL, argument , TO_ROOM );
	      if(IS_IMMORTAL(ch))
                 add_timer( ch, TIMER_DO_FUN,    1               , do_craft_weapon, 1 );
              else if (ch->subclass == SUBCLASS_QUICKWORK )
		 add_timer ( ch , TIMER_DO_FUN , weapon->timer/4 , do_craft_weapon , 1 );
              else
		 add_timer ( ch , TIMER_DO_FUN , weapon->timer,    do_craft_weapon , 1 );
    		 ch->dest_buf = component_list;
    		 return;
	   }
           abort_creation( component_list, ch );
	   send_to_char("&RYou can't figure out how to fit the parts together.\n\r",ch);
    	   return;	
        case 1:
           if ( !ch->dest_buf )
           {
              bug( "do_craft_weapon: NO DEST BUF, POSSIBLE FATAL!" );
              return;
           }
           component_list = ch->dest_buf;
           ch->dest_buf = NULL;
           break;

        case SUB_TIMER_DO_ABORT:
           if( !ch->dest_buf )
           {
              bug( "do_craft_weapon: NO DEST BUF, POSSIBLE FATAL!" );
              return;
           }
           component_list = ch->dest_buf;
           abort_creation( component_list, ch );
           ch->dest_buf = NULL;
           ch->substate = SUB_NONE;
           send_to_char("&RYou are interupted and fail to finish your work.\n\r", ch);
           return;
    }
    assemble_item( component_list, ch );
    return;
}

/* The new wave of engineering functions and mastery.
 * From here on begins the universal crafting function
 * set, along with immside tools to create soft player
 * craftable items. 
 * -Lajos
 */
OBJECT_SCHEMATIC *get_schematic( char *name )
{
   int loop;
   for(loop = 0; loop < top_schematic; loop++)
   {
      if(!str_cmp(schematics_table[loop]->name, name ) )
         return schematics_table[loop];
   }
   return NULL;
}

OBJECT_SCHEMATIC *get_schematic_by_sn( int sn )
{
   if( sn < 0 || sn >= top_schematic )
       return NULL;

   if( top_schematic > sn )
   {
      if( schematics_table[sn] )
         return schematics_table[sn];
   }
   return NULL;
}

sh_int get_schematic_sn( char *name )
{
   int loop;
   for(loop = 0; loop < top_schematic; loop++)
   {
      if(!str_cmp(schematics_table[loop]->name, name ) )
         return loop;
   }
   return -1;
}

/* Component schematics are shared with weapons, from which they were
 * originally written. Most of the weapons functions including the
 * component functions can be found within combat.c.
 * -Lajos 
 */
void remove_component_schematic( OBJECT_SCHEMATIC *schematic, int cn)
{
   int x;
   COMPONENT_DATA * swap;

   for( x = cn; x < (schematic->top_component - 1); x++ )
   {
      /* Swap it out to the end of the array. */
      if( x == cn )
      {
         swap                       = schematic->components[x];
         schematic->components[x]   = schematic->components[x+1];
         schematic->components[x+1] = swap;
         cn++;
      }
   }
   unload_component( schematic->components[--schematic->top_component] );
}

void do_show_schematic( CHAR_DATA *ch, char *argument )
{
   int sn;
   int x, y;
   bool list = TRUE;
   OBJ_SCHEMATIC *schematic;
   char arg1[MAX_INPUT_LENGTH];
   char arg2[MAX_INPUT_LENGTH];
   char arg3[MAX_INPUT_LENGTH];
   int low, high;
   char buf[MAX_STRING_LENGTH];

   argument = one_argument( argument, arg1 );
   argument = one_argument( argument, arg2 );
   argument = one_argument( argument, arg3 );

   if( arg1 && arg1[0] != '\0' )
   {
      if( is_number( arg1 ) )
      {
         if( (schematic = get_schematic_by_sn( atoi(arg1) )) != NULL )
             list = FALSE;
      }
      else if( (schematic = get_schematic( arg1 )) != NULL)
         list = FALSE;
   }
   if( list )
   {
      for( sn = 0; sn < top_schematic; sn++)
      {
        ch_printf(ch, "&w&zSN&w: &B%2d &w&zComponents&w:&B %3d &w&zSchematic Name&w: &B%s\n\r", schematics_table[sn]->sn,
          schematics_table[sn]->top_component, schematics_table[sn]->name );
      }
      return;
   }
   else
   {
     if( arg2 && is_number(arg2) )
     {
        low = atoi(arg2);
        low = URANGE( 0, low, schematic->top_component - 1 );
        if( arg3 && is_number(arg3) )
        {
           high = atoi(arg3);
           high = URANGE( 0, high, schematic->top_component -  1 );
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
        high = schematic->top_component - 1;
     }
   }
   ch_printf( ch, "&w&zSchematic&w:&B %s\n\r", schematic->name );
   ch_printf( ch, "&w&zFlags&w:&B %s\n\r", flag_string( schematic->flags, schematic_flags ) );
   ch_printf( ch, "&w&zSN&w:   &B%-2d &w&zTimer&w: &B%-2d &w&zLayer&w:&B %-2d &w&zVnum&w:&B %-5d\n\r", 
             schematic->sn, schematic->timer, schematic->layer, schematic->vnum );
   ch_printf( ch, "&w&zType&w:&B %d (%s)\n\r", schematic->type, 
            ( schematic->type >= 0 && schematic->type <= MAX_ITEM_TYPE ) ? o_types[schematic->type] : "Invalid type" );
   ch_printf( ch, "&w&zWear flags&w:&B %s\n\r", flag_string( schematic->wear_flags, w_flags ) );
   ch_printf( ch, "&w&zExtra flags&w:&B %s\n\r", flag_string( schematic->extra_flags, o_flags ) );
   ch_printf( ch, "&w&zValue 0&w:&B %20s &w&zValue 3&w:&B %20s\n\r", schematic->value0_dice ? schematic->value0_dice : " ",
                                                                     schematic->value3_dice ? schematic->value3_dice : " " );
   ch_printf( ch, "&w&zValue 1&w:&B %20s &w&zValue 4&w:&B %20s\n\r", schematic->value1_dice ? schematic->value1_dice : " ",
                                                                     schematic->value4_dice ? schematic->value4_dice : " " );
   ch_printf( ch, "&w&zValue 2&w:&B %20s &w&zValue 5&w:&B %20s\n\r", schematic->value2_dice ? schematic->value2_dice : " ", 
                                                                     schematic->value5_dice ? schematic->value5_dice : " " );

   if( schematic->hitchar )
       ch_printf( ch, "&w&zHitchar&w:  %s\n\r", schematic->hitchar );
   if( schematic->hitroom ) 
       ch_printf( ch, "&w&zHitroom&w:  %s\n\r", schematic->hitroom );
   if( schematic->misschar )
       ch_printf( ch, "&w&zMisschar&w: %s\n\r", schematic->misschar );
   if( schematic->missroom )
       ch_printf( ch, "&w&zMissroom&w: %s\n\r", schematic->missroom );

     if( schematic->top_component )
     {
        ch_printf( ch, "\n\r&w&zComponent List:\n\r" );
        for( x = low; x <= high; x++ )
        {
         
           if( schematic->components[x]->type == COMPONENT_OBJ_TYPE )
           {
              if( schematic->components[x]->sn <= MAX_ITEM_TYPE && schematic->components[x]->sn >= 0)
                  ch_printf( ch, "&w&zCN&w: &B%3d &w&zSN&w:  &B%3d &w&zObject Type: &B%s\n\r", x, schematic->components[x]->sn, o_types[schematic->components[x]->sn] );
              else
                  ch_printf( ch, "&w&zCN&w: &B%3d &w&zSN&w:  &B%3d &w&zObject Type: &BInvalid\n\r", x, schematic->components[x]->sn );
           }
           else
           {         
              OBJ_INDEX_DATA *obj;
              obj = get_obj_index( schematic->components[x]->sn );
              if( obj )
                 ch_printf( ch, "&w&zCN&w: &B%3d &w&zSN&w:  &B%3d &w&zObject: &w%s\n\r", x, schematic->components[x]->sn, obj->short_descr );
              else
                 ch_printf( ch, "&w&zCN&w: &B%3d &w&zSN&w:  &B%3d &w&zObject: &BInvalid\n\r", x, schematic->components[x]->sn );
           }
           if( schematic->components[x]->atype == COMPONENT_OBJ_TYPE )
           {
              if( schematic->components[x]->asn <= MAX_ITEM_TYPE && schematic->components[x]->asn >= 0)
                  ch_printf( ch, "&w&zCN&w: &B%3d &w&zASN&w: &B%3d &w&zObject Type: &B%s\n\r", x, schematic->components[x]->asn, o_types[schematic->components[x]->asn] );
              else
                  ch_printf( ch, "&w&zCN&w: &B%3d &w&zASN&w: &B%3d &w&zObject Type: &BInvalid\n\r", x, schematic->components[x]->asn );
           }
           else
           {
              OBJ_INDEX_DATA *obj;
              obj = get_obj_index( schematic->components[x]->asn );
              if( obj )
                 ch_printf( ch, "&w&zCN&w: &B%3d &w&zASN&w: &B%3d &w&zObject: &w%s\n\r", x, schematic->components[x]->asn, obj->short_descr );
              else
                 ch_printf( ch, "&w&zCN&w: &B%3d &w&zASN&w: &B%3d &w&zObject: &BInvalid\n\r", x, schematic->components[x]->asn );
           }
           ch_printf( ch, "&w&zFlags&w: &B%s\n\r", flag_string( schematic->components[x]->flags, component_flags ) );
           if( IS_SET( schematic->components[x]->flags, COMPONENT_AFFECT_DAMAGE )
           ||  IS_SET( schematic->components[x]->flags, COMPONENT_BASE_LEVEL ) )
              ch_printf(ch, "&w&zRelies on components value&w: &B%d\n\r", schematic->components[x]->value );
           if( IS_SET( schematic->components[x]->flags, COMPONENT_OBJECT_VALUE ) )
           {
              ch_printf( ch, "&w&zTransferable values&w:\n\r" );
              ch_printf( ch, "&w&zValue0&w: &B%2d &w&zValue1&w: &B%2d &w&zValue2&w: &B%2d &w&zValue3&w: &B%2d &w&zValue4&w: &B%2d &w&zValue5&w: &B%2d\n\r",
                  schematic->components[x]->transfer_value[0], schematic->components[x]->transfer_value[1], schematic->components[x]->transfer_value[2],
                  schematic->components[x]->transfer_value[3], schematic->components[x]->transfer_value[4], schematic->components[x]->transfer_value[5] );
           }
           if( IS_SET( schematic->components[x]->flags, COMPONENT_COMBINED_VALUES ) )
           {
              ch_printf( ch, "&w&zCombined values&w:\n\r" );
              ch_printf( ch, "&w&zValue0&w: &B%2d &w&zValue1&w: &B%2d &w&zValue2&w: &B%2d &w&zValue3&w: &B%2d &w&zValue4&w: &B%2d &w&zValue5&w: &B%2d\n\r",
                  schematic->components[x]->combined_value[0], schematic->components[x]->combined_value[1], schematic->components[x]->combined_value[2],
                  schematic->components[x]->combined_value[3], schematic->components[x]->combined_value[4], schematic->components[x]->combined_value[5] );
           }
           if( schematic->components[x]->first_affect )
           {
              CAFFECT *paf;
              paf = schematic->components[x]->first_affect;
              for( ; paf; paf = paf->next )
              {
                  showaffect_schematic( ch, paf );
                  /*
                  ch_printf( ch, "&w&zAffects &B%s &w&zby &B%s.&w\n\r", affect_loc_name( paf->location ), paf->modifier );
                  */
              }
           }
           ch_printf(ch, "\n\r");
        }
     }
   return;
}

/* I'm proud of this code, even if it is awfully repetitive.
 * It has provided me with a powerful structure, even if it is written
 * just as poorly as oset.
 * -Lajos
 */
void do_setschematic(CHAR_DATA *ch, char *argument)
{
   char arg1[MAX_INPUT_LENGTH];
   char arg2[MAX_INPUT_LENGTH];
   char arg3[MAX_INPUT_LENGTH];
   char arg4[MAX_INPUT_LENGTH];
   int sn;
   int value;
   int subfield;
   int x, y;

   OBJ_SCHEMATIC *schematic;

   if(!str_cmp(argument, "save") )
   {
      send_to_char("Done.\n\r", ch);
      save_schematics();
      return;
   }
   argument = one_argument(argument, arg1);
   argument = one_argument(argument, arg2);

   if(argument[0] == '\0')
   {
      send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch);
      send_to_char("&w&zSyntax&w: setschematic <type> create newcomponent\n\r", ch );
      send_to_char("&w&zSyntax&w: setschematic save\n\r", ch);
      send_to_char("&w&zFields for schematics are:\n\r", ch);
      send_to_char("&w name     flags    type       timer\n\r", ch );
      send_to_char("&w vnum     layer    wear       extra\n\r", ch );
      send_to_char("&w value0   value1   value2     value3\n\r", ch );
      send_to_char("&w value4   value5   hitroom    hitchar\n\r", ch );
      send_to_char("&w missroom misschar\n\r", ch );
      send_to_char("&w&zFields for components are:\n\r", ch );
      send_to_char("&w csn     rmcaffect    caffect ctype\n\r", ch );
      send_to_char("&w cvalue  rmcomponent  cflags  ctype2\n\r", ch );
      send_to_char("&w tvalue0 tvalue1      tvalue2 csn2\n\r", ch );
      send_to_char("&w tvalue3 tvalue4      tvalue5\n\r", ch );
      send_to_char("&w cvalue0 cvalue1      cvalue2\n\r", ch);
      send_to_char("&w cvalue3 cvalue4      cvalue5\n\r", ch);
      return;
   }
   if((sn = get_schematic_sn(arg1)) == -1)
   {
      sn = atoi(arg1);
      if(sn < 0 || sn >= top_schematic)
      {
         send_to_char("Invalid schematic.\n\r", ch);
         return;
      }
   }
   if(!str_cmp(arg2, "create") )
   {
      if( !str_cmp( argument, "newcomponent" ) )
      {
         if( schematics_table[sn]->top_component < MAX_OBJECT_COMPONENT )
         {
           COMPONENT_DATA *component;
           CREATE( component, COMPONENT_DATA, 1 );
           component->sn = -1;
           component->asn = -1;
           component->flags = 0;
           component->value = 0;
           component->type  = COMPONENT_OBJ_TYPE;
           component->atype = COMPONENT_OBJ_TYPE;
           component->first_affect = NULL;
           component->last_affect  = NULL;
           for( y = 0; y < 6; y++ )
              component->transfer_value[y] = -1;
           schematics_table[sn]->components[schematics_table[sn]->top_component] = component;
           schematics_table[sn]->top_component++;
           send_to_char( "Ok.\n\r", ch);
           return;
         }
         send_to_char("That schematic already has the maximum amount of components. Update max in mud.h\n\r", ch );
         return;
      }
      send_to_char("&w&zSyntax&w: setschematic <type> create newcomponent\n\r", ch );
   }
   if( !str_cmp(arg2, "rmcomponent" ) )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) )
      {
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      remove_component_schematic( schematics_table[sn], subfield );
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "name"))
   {
      smash_tilde(argument );
      if((schematic = get_schematic(argument)) != NULL)
      {
         send_to_char("Schematic name already in use.\n\r", ch);
         return;
      }
      STRFREE(schematics_table[sn]->name);
      schematics_table[sn]->name = STRALLOC( argument );
      send_to_char("Done.\n\r", ch);
      return;
   }
   if( !str_cmp( arg2, "flags" ) )
   {
      if( argument[0] == '\0' )
      {
         do_schematic_flags( ch, "" );
         return;
      }
      while ( argument[0] != '\0' )
      {
         argument = one_argument( argument, arg3 );
         value = get_schematic_flag( arg3 );
         if ( value < 0 )
              ch_printf( ch, "&w&zUnknown schematic flag&w: %s\n\r", arg3 );
         else
              TOGGLE_BIT( schematics_table[sn]->flags, (1 << value) );
      }
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "extra" ) )
   {
      if( argument[0] == '\0' ) 
      {
         do_obj_flags( ch, "" );
         return;
      }
      while ( argument[0] != '\0' )
      {
         argument = one_argument( argument, arg3 );
         value = get_oflag( arg3 );
         if ( value < 0 || value > 31 )
              ch_printf( ch, "&w&zUnknown object flag&w: %s\n\r", arg3 );
         else
              TOGGLE_BIT( schematics_table[sn]->extra_flags, (1 << value) );
      } 
      send_to_char( "Done\n\r", ch );
      return;
   }     
   if(!str_cmp(arg2, "wear" ) )
   {
      if( argument[0] == '\0' ) 
      {
         do_wearlocs( ch, "" );
         return;
      }
      while ( argument[0] != '\0' )
      {
         argument = one_argument( argument, arg3 );
         value = get_wflag( arg3 );
         if ( value < 0 || value > 31 )
              ch_printf( ch, "&w&zUnknown wear flag&w: %s\n\r", arg3 );
         else
              TOGGLE_BIT( schematics_table[sn]->wear_flags, (1 << value) );
      } 
      send_to_char( "Done.\n\r", ch );
      return;
   } 
   if(!str_cmp(arg2, "type") )
   {
      value = get_otype( argument );
      if( value == -1 )      
          value = atoi(argument);
      if( value < 0 || value > MAX_ITEM_TYPE )
      {
         ch_printf( ch, "Valid range is between 0 and %d", MAX_ITEM_TYPE );
         return;
      }
      schematics_table[sn]->type = value;
      send_to_char("Done.\n\r", ch);
      return;
   }
   if(!str_cmp(arg2, "vnum" ) )
   {
      value = atoi(argument);
      if( value <= 0 )
      {
         send_to_char("Use non-negative values please.\n\r", ch );
         return;
      }
      schematics_table[sn]->vnum = value;
      send_to_char("Done.\n\r", ch );
      return;
   }

   if(!str_cmp(arg2, "layer" ) )
   {
      value = atoi(argument);
      if( value < 0 )
      {
         send_to_char("Use non-negative values please.\n\r", ch );
         return;
      }
      schematics_table[sn]->layer = value;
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
      schematics_table[sn]->timer = value;
      send_to_char("Done.\n\r", ch );
      return;
   }

   if(!str_cmp(arg2, "hitchar" ) )
   {
      if( schematics_table[sn]->hitchar )
         STRFREE( schematics_table[sn]->hitchar );
      smash_tilde(argument);
      schematics_table[sn]->hitchar = STRALLOC( argument );
      send_to_char("Done\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "misschar" ) )
   {
      if( schematics_table[sn]->misschar )
         STRFREE( schematics_table[sn]->misschar );
      smash_tilde(argument );
      schematics_table[sn]->misschar = STRALLOC( argument );
      send_to_char("Done.\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "hitroom" ) )
   {
      if( schematics_table[sn]->hitroom )
         STRFREE( schematics_table[sn]->hitroom );
      smash_tilde(argument);
      schematics_table[sn]->hitroom = STRALLOC( argument );
      send_to_char("Done\n\r.", ch );
      return;
   }
   if(!str_cmp(arg2, "missroom" ) )
   {
      if( schematics_table[sn]->missroom )
         STRFREE( schematics_table[sn]->missroom );
      smash_tilde(argument);
      schematics_table[sn]->missroom = STRALLOC( argument );
      send_to_char("Done.\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "value0" ) )
   {
      if( schematics_table[sn]->value0_dice )
         STRFREE( schematics_table[sn]->value0_dice );
      if( str_cmp( argument, "clear" ) )
      {
         smash_tilde(argument);
         schematics_table[sn]->value0_dice = STRALLOC( argument );
      }
      send_to_char("Done\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "value1" ) )
   {
      if( schematics_table[sn]->value1_dice )
         STRFREE( schematics_table[sn]->value1_dice );
      if( str_cmp( argument, "clear" ) )
      {
         smash_tilde(argument);
         schematics_table[sn]->value1_dice = STRALLOC( argument );
      }
      send_to_char("Done\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "value2" ) )
   {
      if( schematics_table[sn]->value2_dice )
         STRFREE( schematics_table[sn]->value2_dice );
      if( str_cmp( argument, "clear" ) )
      {
         smash_tilde(argument);
         schematics_table[sn]->value2_dice = STRALLOC( argument );
      }
      send_to_char("Done\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "value3" ) )
   {
      if( schematics_table[sn]->value3_dice )
         STRFREE( schematics_table[sn]->value3_dice );
      if( str_cmp( argument, "clear" ) )
      {
         smash_tilde(argument);
         schematics_table[sn]->value3_dice = STRALLOC( argument );
      }
      send_to_char("Done\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "value4" ) )
   {
      if( schematics_table[sn]->value4_dice )
         STRFREE( schematics_table[sn]->value4_dice );
      if( str_cmp( argument, "clear" ) )
      {
         smash_tilde(argument);
         schematics_table[sn]->value4_dice = STRALLOC( argument ); 
      }
      send_to_char("Done\n\r", ch );
      return;
   }
   if(!str_cmp(arg2, "value5" ) )
   {
      if( schematics_table[sn]->value5_dice )
         STRFREE( schematics_table[sn]->value5_dice );
      if( str_cmp( argument, "clear" ) )
      {
         smash_tilde(argument);
         schematics_table[sn]->value5_dice = STRALLOC( argument );
      }
      send_to_char("Done\n\r", ch );
      return;
   }

   /* Now onto the component section */
   if(!str_cmp(arg2, "cflags") )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) )
      {
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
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
              TOGGLE_BIT( schematics_table[sn]->components[subfield]->flags, (1 << value ) );
      }
      send_to_char("Done.\n\r", ch);
      return;
   }
   if( !str_cmp(arg2, "csn" ) || !str_cmp(arg2, "csn2") )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) )
      {
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      if( schematics_table[sn]->components[subfield]->type == COMPONENT_OBJ_TYPE )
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
         schematics_table[sn]->components[subfield]->sn = value;
      else
         schematics_table[sn]->components[subfield]->asn = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp(arg2, "ctype" ) || !str_cmp(arg2, "ctype2") )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number( argument ) )
      {
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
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
      if( !str_cmp(arg2, "ctype" ) )
         schematics_table[sn]->components[subfield]->type = value;
      else
         schematics_table[sn]->components[subfield]->atype = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp(arg2, "cvalue" ) )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number( argument ) )
      {
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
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
      schematics_table[sn]->components[subfield]->value = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp(arg2, "tvalue0" ) )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number( argument ) )
      {
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      value = atoi(argument);
      if( value < -1 || value > 5 )
      {
         send_to_char( "Object value must be between -1 and 5.\n\r", ch );
         return;
      }
      /* Clear out anything else transferring to this value */
      for( x = 0; x < schematics_table[sn]->top_component; x++ )
         for( y = 0; y < 6; y++ )
            if( schematics_table[sn]->components[x]->transfer_value[y] == value )
                schematics_table[sn]->components[x]->transfer_value[y] = -1;
      schematics_table[sn]->components[subfield]->transfer_value[0] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp(arg2, "tvalue1" ) )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number( argument ) )
      {
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      value = atoi(argument);
      if( value < -1 || value > 5 )
      {
         send_to_char( "Object value must be between -1 and 5.\n\r", ch );
         return;
      }
      /* Clear out anything else transferring to this value */
      for( x = 0; x < schematics_table[sn]->top_component; x++ )
         for( y = 0; y < 6; y++ )
            if( schematics_table[sn]->components[x]->transfer_value[y] == value )
                schematics_table[sn]->components[x]->transfer_value[y] = -1;
      schematics_table[sn]->components[subfield]->transfer_value[1] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp(arg2, "tvalue2" ) )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number( argument ) )
      {
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      value = atoi(argument);
      if( value < -1 || value > 5 )
      {
         send_to_char( "Object value must be between -1 and 5.\n\r", ch );
         return;
      }
      /* Clear out anything else transferring to this value */
      for( x = 0; x < schematics_table[sn]->top_component; x++ )
         for( y = 0; y < 6; y++ )
            if( schematics_table[sn]->components[x]->transfer_value[y] == value )
                schematics_table[sn]->components[x]->transfer_value[y] = -1;
      schematics_table[sn]->components[subfield]->transfer_value[2] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp(arg2, "tvalue3" ) )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number( argument ) )
      {
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      value = atoi(argument);
      if( value < -1 || value > 5 )
      {
         send_to_char( "Object value must be between -1 and 5.\n\r", ch );
         return;
      }
      /* Clear out anything else transferring to this value */
      for( x = 0; x < schematics_table[sn]->top_component; x++ )
         for( y = 0; y < 6; y++ )
            if( schematics_table[sn]->components[x]->transfer_value[y] == value )
                schematics_table[sn]->components[x]->transfer_value[y] = -1;
      schematics_table[sn]->components[subfield]->transfer_value[3] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp(arg2, "tvalue4" ) )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number( argument ) )
      {
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      value = atoi(argument);
      if( value < -1 || value > 5 )
      {
         send_to_char( "Object value must be between -1 and 5.\n\r", ch );
         return;
      }
      /* Clear out anything else transferring to this value */
      for( x = 0; x < schematics_table[sn]->top_component; x++ )
         for( y = 0; y < 6; y++ )
            if( schematics_table[sn]->components[x]->transfer_value[y] == value )
                schematics_table[sn]->components[x]->transfer_value[y] = -1;
      schematics_table[sn]->components[subfield]->transfer_value[4] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp(arg2, "tvalue5" ) )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number( argument ) )
      {
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      value = atoi(argument);
      if( value < -1 || value > 5 )
      {
         send_to_char( "Object value must be between -1 and 5.\n\r", ch );
         return;
      }
      /* Clear out anything else transferring to this value */
      for( x = 0; x < schematics_table[sn]->top_component; x++ )
         for( y = 0; y < 6; y++ )
            if( schematics_table[sn]->components[x]->transfer_value[y] == value )
                schematics_table[sn]->components[x]->transfer_value[y] = -1;
      schematics_table[sn]->components[subfield]->transfer_value[5] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }
   if( !str_cmp(arg2, "cvalue0" ) )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number( argument ) )
      {
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      value = atoi(argument);
      if( value < -1 || value > 5 )
      {
         send_to_char( "Object value must be between -1 and 5.\n\r", ch );
         return;
      }
      schematics_table[sn]->components[subfield]->combined_value[0] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }


   if( !str_cmp(arg2, "cvalue1" ) )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number( argument ) )
      {
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      value = atoi(argument);
      if( value < -1 || value > 5 )
      {
         send_to_char( "Object value must be between -1 and 5.\n\r", ch );
         return;
      }
      schematics_table[sn]->components[subfield]->combined_value[1] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }

   if( !str_cmp(arg2, "cvalue2" ) )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number( argument ) )
      {
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      value = atoi(argument);
      if( value < -1 || value > 5 )
      {
         send_to_char( "Object value must be between -1 and 5.\n\r", ch );
         return;
      }
      schematics_table[sn]->components[subfield]->combined_value[2] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }

   if( !str_cmp(arg2, "cvalue3" ) )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number( argument ) )
      {
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      value = atoi(argument);
      if( value < -1 || value > 5 )
      {
         send_to_char( "Object value must be between -1 and 5.\n\r", ch );
         return;
      }
      schematics_table[sn]->components[subfield]->combined_value[3] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }

   if( !str_cmp(arg2, "cvalue4" ) )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number( argument ) )
      {
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      value = atoi(argument);
      if( value < -1 || value > 5 )
      {
         send_to_char( "Object value must be between -1 and 5.\n\r", ch );
         return;
      }
      schematics_table[sn]->components[subfield]->combined_value[4] = value;
      send_to_char( "Done.\n\r", ch );
      return;
   }

   if( !str_cmp(arg2, "cvalue5" ) )
   {
      argument = one_argument(argument, arg3);
      if( !is_number( arg3 ) || !is_number( argument ) )
      {
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      value = atoi(argument);
      if( value < -1 || value > 5 )
      {
         send_to_char( "Object value must be between -1 and 5.\n\r", ch );
         return;
      }
      schematics_table[sn]->components[subfield]->combined_value[5] = value;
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
         send_to_char("&w&zSyntax&w: setschematic <type> <field> <subfield> <value>\n\r", ch );
         return;
      }
      subfield = atoi(arg3);
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }

        argument = one_argument( argument, arg4 );
        if ( !arg4 || arg4[0] == '\0' || !argument || argument[0] == 0 )
        {
           send_to_char( "&WUsage&w: setschematic <type> caffect <location> <value>\n\r", ch );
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
        LINK( paf, schematics_table[sn]->components[subfield]->first_affect, 
                   schematics_table[sn]->components[subfield]->last_affect, next, prev );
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
      if( subfield < 0 || subfield >= schematics_table[sn]->top_component )
      {
         send_to_char("Value out of range.\n\r", ch );
         return;
      }
      value = atoi(argument);
      x = 0;
      for( paf = schematics_table[sn]->components[subfield]->first_affect; paf; paf = paf->next )
      {
         if( x == value )
         {
            UNLINK( paf, schematics_table[sn]->components[subfield]->first_affect, 
                         schematics_table[sn]->components[subfield]->last_affect, next, prev );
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
   do_setschematic(ch, "");
   return;
}

/* Add a schematic into the schematics table. Well, since I'm using a super changing algorithm
 * I figured this was very appropriate.
 * -Lajos
 */
void do_makeschematic( CHAR_DATA *ch, char *argument )
{
   OBJ_SCHEMATIC *schematic;

   if( argument[0] == '\0' )
   {
      send_to_char("&w&zSyntax&w: makeschematic <name>\n\r", ch);
      return;
   }
   if(top_schematic >= MAX_OBJ_SCHEMATIC)
   {
      send_to_char("To make more schematics, update hardcoded maximum.", ch);
      return;
   }
   if((schematic = get_schematic(argument)) != NULL )
   {
      send_to_char("Schematic already exists.\n\r", ch);
      return;
   }
   CREATE(schematic, OBJ_SCHEMATIC, 1);
   schematic->name          = STRALLOC(argument);
   schematic->top_component = 0;
   schematic->type          = 0;
   schematic->sn            = top_schematic;
   schematic->vnum          = 0;
   schematic->timer         = 0;
   schematic->flags         = 0;
   schematic->wear_flags    = 0;
   schematic->extra_flags   = 0;
   schematic->layer         = 0;
   schematic->hitchar       = NULL;
   schematic->hitroom       = NULL;
   schematic->misschar      = NULL;
   schematic->missroom      = NULL;
   schematic->value1_dice   = NULL;
   schematic->value2_dice   = NULL;
   schematic->value3_dice   = NULL;
   schematic->value4_dice   = NULL;
   schematic->value5_dice   = NULL;
   schematics_table[top_schematic] = schematic;
   top_schematic++;
   send_to_char("Done.\n\r", ch );
   return;
}

/* What makes the schematics possible, the universal lookup table.
 * -Lajos
 */
sh_int get_crafting_sn( sh_int ssn )
{
   int wearlocs, type;
   if( ssn < 0 || ssn > top_schematic )
      return -1;
   wearlocs = schematics_table[ssn]->wear_flags;
   type = schematics_table[ssn]->type;
   switch( type )
   {
   default: return -1; 
   case ITEM_ARMOR:  if( IS_SET( wearlocs, ITEM_WEAR_WRIST) || IS_SET(wearlocs, ITEM_WEAR_FINGER) 
                      || IS_SET( wearlocs, ITEM_WEAR_NECK)  || IS_SET(wearlocs, ITEM_WEAR_EYES)
                      || IS_SET( wearlocs, ITEM_WEAR_EARS)  || IS_SET(wearlocs, ITEM_WEAR_TRINKET) )
                         return gsn_makejewelry;
                     if( IS_SET( wearlocs, ITEM_WEAR_SHIELD ) )
                         return gsn_makeshield;
                         return gsn_makearmor;
   case ITEM_CARMOR:     return gsn_makearmor;
   case ITEM_FURNITURE:  return gsn_makefurniture;
   case ITEM_GRENADE:    
   case ITEM_LANDMINE:   return gsn_makeexplosive;
   case ITEM_HOLSTER:    
   case ITEM_DRINK_CON:  
   case ITEM_SPEED_LOADER: 
   case ITEM_WORKSPACE:
   case ITEM_CONTAINER:  return gsn_makecontainer;
   case ITEM_BLOWGUN:    return gsn_makeblowgun;
   case ITEM_BLOWDART:   /* return gsn_makeblowdart; -This seems utterly redundant now though. -Lajos */
   case ITEM_DART:       return gsn_makedart;
   case ITEM_INOCULATOR: return gsn_makeinoculator;
   case ITEM_MEDPAC:     return gsn_makemedpac;
   case ITEM_SHOT:       return gsn_makeshot;
   case ITEM_ELIXIR:     return gsn_brew;
   case ITEM_TRAP_KIT:   return gsn_maketrap;
   case ITEM_MAGAZINE:
   case ITEM_FLECHETTE: 
   case ITEM_AMMO:
   case ITEM_BATTERY:
   case ITEM_SLUGAMMO:
   case ITEM_FUELCELL:
   case ITEM_BOLT:       return gsn_makeammo;
   case ITEM_KEYRING:
   case ITEM_LOCKPICK:   
   case ITEM_OVEN:
   case ITEM_PIECE:
   case ITEM_REPAIRKIT: 
   case ITEM_DEFIBULATOR:
   case ITEM_TOOLKIT:    return gsn_maketool;
   case ITEM_LIGHT:
   case ITEM_CIRCUIT:  
   case ITEM_DETONATOR: 
   case ITEM_COMLINK:    return gsn_make_electronics;
   case ITEM_RAWSPICE: 
   case ITEM_SPICE:      return gsn_spice_refining;
   case ITEM_SALVE:
   case ITEM_PILL:
   case ITEM_POTION:
   case ITEM_MEDICINE:   return gsn_makemedicine;
   case ITEM_RESIN: 
   case ITEM_CRYSTAL:    return gsn_force_alchemy; 
   case ITEM_RARE_METAL: 
   case ITEM_DURASTEEL: 
   case ITEM_DURAPLAST:  return gsn_smelt;
   }
   return -1;
}

sh_int get_weapon_crafting_sn( sh_int weapon_type )
{
    int wfamily;

    if( weapon_type < 0 || weapon_type > top_weapon )
        return -1;
    wfamily = weapons_table[weapon_type]->type;
    switch( wfamily )
    {
    default:                   return -1;
    case FWEAPON_NONE:         return gsn_makeunarmed;
    case FWEAPON_AXE:          return gsn_makeaxe;
    case FWEAPON_BLADE:        return gsn_makeblade;
    case FWEAPON_LIGHTSABER:   return (IS_SET(weapons_table[weapon_type]->flags, WEAPON_DUAL_WIELDED) ? gsn_doublelightsaber_crafting 
                                                                                                      : gsn_lightsaber_crafting );
    case FWEAPON_WHIP:         return gsn_makewhip;
    case FWEAPON_BLASTER:      return gsn_makeblaster;
    case FWEAPON_FLAMETHROWER: return gsn_makeflamethrower;
    case FWEAPON_BLUDGEON:     return gsn_makebludgeon; 
    case FWEAPON_BOWCASTER:    return gsn_makebowcaster;
    case FWEAPON_SWORD:        return gsn_makesword;
    case FWEAPON_SPEAR:        return gsn_makeforcepike;
    case FWEAPON_SLUGTHROWER:  return gsn_makeslugthrower;
    case FWEAPON_FLECHETTE:    return gsn_makeflechette;
    case FWEAPON_IMPROVISED:   return gsn_improvise_weapon;
    }
}

/* The universal item crafting function, HURRAH!
 * This function will serve as a handler for all crafting. 
 * All the other make style commands are now obsolete.
 * -Lajos
 */
void do_craft_item( CHAR_DATA *ch, char *argument )
{
    bool rename;
    bool found_schematic = FALSE;
    char arg2[MAX_STRING_LENGTH];
    OBJ_SCHEMATIC *schematic;
    COMPONENT_LIST *component_list;
    int sn, chance;
    char buf[MAX_STRING_LENGTH];

    if( IS_NPC(ch) )
        return;

    switch( ch->substate )
    { 
    	default:
           argument = one_argument( argument, arg2 );

           if( arg2 && arg2[0] != '\0' )
           {
             if( is_number( arg2 ) )
             {
                if( (schematic = get_schematic_by_sn( atoi(arg2) )) != NULL )
                   found_schematic = TRUE;
                else
                   found_schematic = FALSE;
             }
             else if( (schematic = get_schematic( arg2 )) != NULL)
                found_schematic = TRUE;
             else
                found_schematic = FALSE;
           }
    	        
           if( !found_schematic )
           {
              send_to_char( "You need to select a schematic to craft.\n\r", ch );
              return;
           }
           rename = IS_SET( schematic->flags, SCHEMATIC_NO_RENAME ) ? FALSE
                                                                    : TRUE;
    	   if ( (arg2[0] == '\0' || argument[0] == '\0') && rename )
           {
              send_to_char( "&RUsage: craft_item <type> <name>\n\r&w", ch);
              return;   
           }

           if( !IS_SET( schematic->flags, SCHEMATIC_CRAFTABLE ) )
           {
              send_to_char( "The schematic you are trying to use is not craftable.\n\r", ch );
              return;
           }
           if( IS_SET( schematic->flags, SCHEMATIC_SECRET ) )
           {
              send_to_char( "Unknown schematics can only be accessed through the crafting menu.\n\r", ch );
              return;
           }
           if( !IS_NPC(ch) && IS_SET( schematic->flags, SCHEMATIC_TAILOR ) && ch->subclass != SUBCLASS_TAILOR )
           {
              send_to_char( "Only a tailor has the refined skills to craft that.\n\r", ch );
              return;
           }
           sn = get_crafting_sn( schematic->sn );
           if( sn == -1 )
           {
               send_to_char( "The schematic cannot be crafted.\n\r", ch );
               return;
           }
           if( !IS_NPC(ch) && !knows_skill(ch, sn) )
           {
               sn = get_juryrig_sn( sn );
               if( !knows_skill(ch, sn ) )
               {
                  send_to_char( "You do not have the skill to craft that.\n\r", ch );
                  return;
               }
           }     

           if( !IS_SET( ch->in_room->room_flags, ROOM_FACTORY ) )
           {
              if( !IS_NPC(ch) && ch->subclass != SUBCLASS_JURYRIGGER )
              {
                 ch_printf( ch, "&RYou need to be in an environment with tools to craft a %s.\n\r", schematic->name );
                 return; 
              }
           }
           CREATE( component_list, COMPONENT_LIST, 1 );
           component_list->gsn = sn;
           component_list->type = SCHEMATIC_LIST;
           component_list->sn   = schematic->sn;
           component_list->workspace = NULL;
           component_list->component_enabled = 0;
           strcpy( component_list->name, argument );
           smash_tilde( component_list->name );

           if( !assemble_components( component_list, ch, schematic->components, schematic->top_component ) )
           {
               abort_creation( component_list, ch );
               return;
           }
           chance = get_skill_percent(ch, sn);

           if ( number_percent( ) < chance )
           {    	
              sprintf( buf, "You begin to craft %s", schematic->name );
              act( AT_PLAIN, buf, ch, NULL, NULL, TO_CHAR );
              sprintf( buf, "$n begins the long process of crafting %s.", schematic->name );
              act( AT_PLAIN, buf, ch, NULL, argument , TO_ROOM );
	      if(IS_IMMORTAL(ch))
                 add_timer(  ch,  TIMER_DO_FUN,    1                , do_craft_item, 1 );
              else if (ch->subclass == SUBCLASS_QUICKWORK )
		 add_timer ( ch , TIMER_DO_FUN , schematic->timer/4 , do_craft_item , 1 );
              else
		 add_timer ( ch , TIMER_DO_FUN , schematic->timer,    do_craft_item , 1 );
              ch->dest_buf = component_list;
    	      return;
	   } 
           abort_creation( component_list, ch );
	   send_to_char("&RYou can't figure out how to fit the parts together.\n\r",ch);
    	   return;	
    	case 1: 
    	   if ( !ch->dest_buf )
           {
              bug( "do_craft_item: NO DEST BUF, POSSIBLE FATAL!" );
    	      return;
           }
           component_list = ch->dest_buf;
           ch->dest_buf = NULL;
    	   break;
    		
    	case SUB_TIMER_DO_ABORT:
           if( !ch->dest_buf )
           {
              bug( "do_craft_item: NO DEST BUF, POSSIBLE FATAL!" );
              return;
           }
           component_list = ch->dest_buf;
           abort_creation( component_list, ch );
           ch->dest_buf = NULL;
           ch->substate = SUB_NONE;    		                                   
    	   send_to_char("&RYou are interupted and fail to finish your work.\n\r", ch);
    	   return;
    }
    assemble_item( component_list, ch );
    return;
}

/* I'd rather use a switch here, but it won't accept non-constant values under case labels.
 * Perhaps it might be better to swap it over as another item type interpreter. This works
 * for now.
 * -Lajos
 */
sh_int get_juryrig_sn( int sn ) 
{ 
   if( sn == gsn_makeexplosive )
      return gsn_juryrig_explosives;
   if( sn == gsn_maketrap )
      return gsn_juryrig_trap;
   return sn;
}

/* 
 * Originally the crafting functions handled this independently, 
 * but I wanted to make a more cohesive list, and be able to 
 * utilize some sort of menu system. This would require having 
 * components save the object list instead of resampling after 
 * the timer like stock engineering would. Therefore even stock 
 * engineering needed to be able to handle this.
 * 
 * -Lajos
 */
bool assemble_components( COMPONENT_LIST *component_list, CHAR_DATA *ch, COMPONENT_DATA *test_components[MAX_COMPONENT], sh_int top_component )
{
   bool components_met[MAX_COMPONENT];
   int x;
   LIQUID_DATA *liquid;
   OBJ_DATA *obj, *next_content;
   OBJ_INDEX_DATA *component;

   component_list->top_component = 0;
   for( x = 0; x < MAX_COMPONENT; x++ )
   {
       component_list->components[x] = NULL;
       component_list->data[x]       = NULL;
       components_met[x]             = FALSE;
   }

   /* By doing it by last content, we miss out on any items that are stacked.
    * But we do it as last content to make sure it was their most recent item handled.
    * As a protection measure, we should reloop the component list with the split object.
    * But then return to our point in the list, so no duplicates are counted.
    * Another new innovation is pre-extracting the object so any interruptions will not
    * destroy the engineered item, i.e. theft. This required the abort_creation function
    * to return components.
    * -Lajos
    */
    for ( obj = ch->last_carrying; obj; obj = next_content )
    {
        next_content = obj->prev_content;
        for( x = 0; x < top_component; x++ )
        {
           if( components_met[x] == TRUE )
               continue;
           if( IS_SET( test_components[x]->flags, COMPONENT_SECRET ) ) /* Secret components must be manually input. */
               continue; 
           switch( test_components[x]->type )
           {
           default:
           case COMPONENT_OBJ_TYPE:
              if( obj->item_type == test_components[x]->sn )
                 components_met[x] = TRUE;
                 break;
           case COMPONENT_OBJ_VNUM:
              if( obj->pIndexData->vnum == test_components[x]->sn )
                 components_met[x] = TRUE;
                 break;
           }
           if( components_met[x] == FALSE && test_components[x]->asn != -1 ) /* Let's try for the alternative now */
           {
              switch( test_components[x]->atype )
              {
              case COMPONENT_OBJ_TYPE:
                 if( obj->item_type == test_components[x]->asn )
                    components_met[x] = TRUE;
                    break;
              case COMPONENT_OBJ_VNUM:
                 if( obj->pIndexData->vnum == test_components[x]->asn )
                    components_met[x] = TRUE;
                    break;
              }
           }
           if( components_met[x] == TRUE )
           {
           /* Check for a false positive because of liquid components */
              if( IS_SET( test_components[x]->flags, COMPONENT_LIQUID ) )
              {
                 if( obj->item_type != ITEM_DRINK_CON ) /* Busted schematic */
                 {
                    bug( "assemble_components: liquid assigned to non-drinkcon, Type: %s ID: %d",  
                         component_list->type == WEAPON_LIST ? "Weapon"
                                                             : "Schematic", component_list->sn );
                    return FALSE;
                 }
                 components_met[x] = FALSE;
                 if( obj->value[1] <= 0 ) /* It is empty, what a damn shame */
                     continue;
                 if( IS_SET( test_components[x]->flags, COMPONENT_ALCOHOL ) )
                 {
                     liquid = get_liq_index( obj->value[2] );
                     if( liquid == NULL )
                         continue;
                     if( liquid->mod[COND_DRUNK] < 2 )
                         continue; /* 2 is a really weak beer */
                 }
                 else if( IS_SET( test_components[x]->flags, COMPONENT_NOT_ALCOHOL ) )
                 {
                     liquid = get_liq_index( obj->value[2] );
                     if( liquid == NULL )
                         continue;
                     if( liquid->mod[COND_DRUNK] > 0 ) /* No tolerance here. */
                         continue;
                 }
                 components_met[x] = TRUE;
              }
              component_list->data[component_list->top_component] = test_components[x];             
              if( obj->count > 1 )
              {
                  separate_obj( obj );
                  obj_from_char( obj );
                  component_list->components[component_list->top_component] = obj;
                  component_list->top_component++;
                  obj = ch->last_carrying;
                  x = 0;
              }
              else
              {
                  obj_from_char( obj );
                  component_list->components[component_list->top_component] = obj;
                  component_list->top_component++;
                  break;
              }
           }
        }
    }  

    for( x = 0; x < top_component; x++ )
    {
        if( components_met[x] == FALSE && IS_SET( test_components[x]->flags, COMPONENT_REQUIRED ) )
        {
            if( IS_SET( test_components[x]->flags, COMPONENT_SECRET ) )
            {
                send_to_char("You're missing something, but you're not quite sure what.\n\r", ch );
                return FALSE;
            }
            switch( test_components[x]->type )
            {
            default:
            case COMPONENT_OBJ_TYPE:
                if( test_components[x]->sn <= MAX_ITEM_TYPE && test_components[x]->sn >= 0 )
                    ch_printf( ch, "%s is required to create this object.\n\r", o_types[test_components[x]->sn] );
                else
                    ch_printf( ch, "Something is required to create this that doesn't exist. Contact administration.\n\r" );
                break;
            case COMPONENT_OBJ_VNUM:
                component = get_obj_index( test_components[x]->sn );
                if( component )
                    ch_printf( ch, "%s is required to create this object.\n\r", component->short_descr );
                else
                    ch_printf( ch, "Something is required to create this that doesn't exist. Contact administration.\n\r"  );
                break;
            }
            return FALSE;
        }
    }
    return TRUE;
}

bool is_juryrigged( sh_int sn )
{
   if( sn == gsn_juryrig_explosives || sn == gsn_juryrig_trap )
      return TRUE;
   return FALSE;
}

void abort_creation( COMPONENT_LIST *component_list, CHAR_DATA *ch)
{
   release_components( component_list, ch );
   free_component_list( component_list );
   return;
}

void release_components( COMPONENT_LIST *component_list, CHAR_DATA *ch )
{
   int x;
   for( x = 0; x < component_list->top_component; x++ )
   {
       component_list->data[x] = NULL;
       if( component_list->workspace != NULL )
           obj_to_obj( component_list->components[x], component_list->workspace );
       else
           obj_to_char( component_list->components[x], ch );
   }
   component_list->top_component = 0;
   if( component_list->workspace != NULL )
   {
      obj_to_char( component_list->workspace, ch );
      component_list->workspace = NULL;
   }
}       

void free_component_list( COMPONENT_LIST *component_list )
{
   DISPOSE( component_list );
}

void assemble_item( COMPONENT_LIST *component_list, CHAR_DATA *ch )
{
   int vnum;
   OBJ_SCHEMATIC *schematic = NULL;
   WEAPON_DATA   *weapon    = NULL;
   int x, chance, charge;
   OBJ_DATA *obj;
   OBJ_DATA *newobj;
   OBJ_INDEX_DATA *pObjIndex;
   int level, weight, cost, extra, numquality, quality;
   bool juryrigged = FALSE, rename = TRUE;
   char buf[MAX_STRING_LENGTH], buf2[MAX_STRING_LENGTH];
   char obj_name[MAX_STRING_LENGTH];
   int combined_values[6];
   int is_combined_value[6];

   obj_name[0] = '\0';

   if( component_list->type == WEAPON_LIST )
   {
      if( component_list->sn < 0 || component_list->sn >= top_weapon )
      {
         abort_creation( component_list, ch );
         return;
      }
      weapon = weapons_table[component_list->sn];
      vnum   = weapon->vnum;
      extra  = 0;
   }
   else if( component_list->type == SCHEMATIC_LIST )
   {
      if( component_list->sn < 0 || component_list->sn >= top_schematic )
      {
         abort_creation( component_list, ch );
         return; 
      }
      schematic = schematics_table[component_list->sn];
      vnum      = schematic->vnum;
      extra     = schematic->extra_flags;
      if( IS_SET(schematic->flags, SCHEMATIC_NO_RENAME ) )
          rename = FALSE;
   }
   else
   {
      bug( "assemble_item: invalid table specified: %d", component_list->type );
      abort_creation( component_list, ch );
      return;
   }

   level  = get_skill_percent(ch, component_list->gsn);

   chance = level;
   /* Improved concentration bonus */
   if( knows_skill( ch, gsn_improved_concentration ) )
       chance += 50;

   if( is_juryrigged( component_list->gsn ) )
       juryrigged = TRUE;
   
   pObjIndex = get_obj_index(vnum);       
   if( pObjIndex == NULL )
   {
      ch_printf( ch, "The item you are attempting to create does not exist. Contact administration.\n\r" );
      abort_creation( component_list, ch );
      return;
   }
   newobj = create_object( pObjIndex, level );
   cost = 0;
   weight = 0;
   numquality = 0;
   quality = 0;
   charge = 0;

   for( x = 0; x < 6; x++ )
   {
       combined_values[x] = 0;
       is_combined_value[x] = -1; 
   }

   /* The components list is already established and confirmed. Now we just need to setup the item */
   for( x = 0; x < component_list->top_component; x++ )
   {
        if( IS_SET( component_list->data[x]->flags, COMPONENT_AMMO ) )
        {
            charge = component_list->components[x]->value[0];
        }
        if( IS_SET( component_list->data[x]->flags, COMPONENT_TRANSFER_AFFECT ) )
        {
           transfer_affects( component_list->components[x], newobj );
        }
        if( IS_SET( component_list->data[x]->flags, COMPONENT_TRANSFER_EXTRA ) )
        {
           if( !IS_SET( extra, component_list->components[x]->extra_flags ) )
               SET_BIT( extra, component_list->components[x]->extra_flags );
        }
        if( IS_SET( component_list->data[x]->flags, COMPONENT_AFFECT_DAMAGE ) )
        {
            numquality++;
            quality += component_list->components[x]->value[component_list->data[x]->value];
        }
        if( IS_SET( component_list->data[x]->flags, COMPONENT_BASE_LEVEL ) )
        {
            level = component_list->components[x]->value[component_list->data[x]->value];
        }
        if( IS_SET( component_list->data[x]->flags, COMPONENT_OBJECT_VALUE ) )
        {  
            int y, z;
            /* This is a real ugly hack, but may be necessary for some items, such as slugammo.
             * THIS FUNCTION IS ONLY FOR USE AS A LAST RESORT, THE DICE ROLL ON THE OBJECT WILL TAKE 
             * PRECEDENCE AND THERE IS GREAT POTENTIAL FOR OVERLAP IN COMPONENTS.
             * AMENDED: DICE ROLL CAN FACTOR IN THE OBJECT VALUE AS PART OF THE LEVEL
             * IF SPECIFIED IN SCHEMATIC FLAGS. OVERLAP ISSUE IS STILL UNATTENDED TO, BE WARY.
             * -Lajos 
             */
            for( y = 0; y < 6; y++ )
            {
                z = component_list->data[x]->transfer_value[y];
                if( z > -1 && z < 6 )
                      newobj->value[z] = component_list->components[x]->value[y];
            }
        }
        if( IS_SET( component_list->data[x]->flags, COMPONENT_COMBINED_VALUES ) ) 
        {
            /* This is an even uglier hack than before, but is used to compound items together. 
             * Overrides dice roll values entirely. Overlap is impossible, as values are combined.
             * Takes precedence over COMPONENT_OBJECT_VALUE
             ****** IMPORTANT ***** This will stack bitvectors it is not pure addition.
             */
             int y, z;
             for( y = 0; y < 6; y++ )
             {
                 z = component_list->data[x]->combined_value[y];
                 if( z > -1 && z < 6 )
                 {
                    SET_BIT( combined_values[z], component_list->components[x]->value[y] );
                    is_combined_value[z] = 1;
                 }
             }
        }
        /* There is a great potential here for overlap so be careful when using this function.
         * -Lajos 
         */
        if( !rename && IS_SET( component_list->data[x]->flags, COMPONENT_NAME ) ) 
            strcpy( obj_name, component_list->components[x]->short_descr );                      
        if( !IS_SET( component_list->data[x]->flags, COMPONENT_NOT_CONSUMED ) )
        {
            /* Let's make consumables affect cost only */
            if( !IS_SET( component_list->data[x]->flags, COMPONENT_LIQUID ) )
            {
                cost   += component_list->components[x]->cost;
                /* Salvaging, an idea by Soul. Treat all items like containers and you can retrieve them later */
                if( IS_SET( component_list->data[x]->flags, COMPONENT_SALVAGEABLE ) )
                   obj_to_obj( component_list->components[x], newobj );
                else
                {
                   weight += component_list->components[x]->weight;
                   extract_obj( component_list->components[x] );
                }
                component_list->components[x] = NULL;
            }
            else
            {   /* Decriment the fluid level */
                obj_to_char( component_list->components[x], ch );
                component_list->components[x]->value[1]--;
            }
        }
        else
        {
            if( component_list->workspace != NULL )
                obj_to_obj( component_list->components[x], component_list->workspace );
            else
                obj_to_char( component_list->components[x], ch ); /* we originally took the item from them to start the process, return it */
        }
        if( component_list->data[x]->first_affect )
            transfer_affectlist( component_list->data[x]->first_affect, newobj, ch, level );
    }
    condense_apply_types(newobj);
    
    if( numquality ) /* More than one object doesn't mean better quality */
       quality /= numquality;

    level += quality;
    
    if( component_list->workspace != NULL )
    {
        obj_to_char( component_list->workspace, ch );
        component_list->workspace = NULL;
    }

    /* Factor in bonuses/penalties */
    if( schematic != NULL )
    {
        if( ch->subclass == SUBCLASS_TAILOR && ( schematic->type == ITEM_ARMOR || schematic->type == ITEM_CARMOR ) )
        {
            level *= 1.1;
            cost  *= 1.1; /* Extra price for extra greatness */
        }
    }
    if( weapon != NULL )
    {
        if( ch->subclass == SUBCLASS_WEAPONSMITH )
        {
            level *= 1.1;
            cost  *= 1.1;
        }
    }
    if( !IS_NPC(ch) && skill_table[component_list->gsn]->guild == MEDICAL_ABILITY && ch->subclass == SUBCLASS_DOCTOR )
    {
        level *= 1.5;
        cost  *= 1.5;
    }
    if( juryrigged )
    {  /* Lets make juryrigged items less valuable */
        if( ch->subclass == SUBCLASS_JURYRIGGER )
        {
            level *= 0.75;
            cost  *= 0.75;
        }
        else
        {
            cost  /= 2;
            level /= 2;
        }
    }
    /* Generic item applies */
    obj              = newobj;
    obj->extra_flags = extra;
    obj->weight      = obj->weight + (weight/2); /* Weight of the objects used in construction and initial weight */
    obj->level       = level;
    obj->cost        = URANGE(1, cost * 1.75, 2000000000);  /* Components plus seventy-five percent sound reasonable? */

    /* Schematic definitions */
    if( schematic != NULL )
    {
        obj->item_type   = schematic->type;
        obj->wear_flags  = schematic->wear_flags;
        obj->layers      = schematic->layer;
        if( rename )  /* Player named */
        {
           STRFREE( obj->name );
           sprintf( buf, "%s %s %s", component_list->name, schematic->name, component_list->keywords );
           obj->name = STRALLOC( stripclr( buf ) );
           strcpy( buf, component_list->name );
           STRFREE( obj->short_descr );
           obj->short_descr = STRALLOC( buf );       
           sprintf( buf, obj->description, component_list->name );
           STRFREE( obj->description );
           obj->description = STRALLOC( buf );
        }
        else /* Name is locked to the object/schematic */
        {
            if( obj_name[0] != '\0' ) /* We've got a component based name here, so use the objects name instead */
            {
                sprintf( buf, "%s %s %s", schematic->name, obj_name, component_list->keywords );
                STRFREE( obj->name  );
                obj->name = STRALLOC( buf );
                sprintf( buf, obj->short_descr, obj_name );
                STRFREE( obj->short_descr );
                obj->short_descr = STRALLOC(buf);
                sprintf( buf2, obj->description, buf );
                STRFREE( obj->description );
                obj->description = STRALLOC( buf2 );
            }
            else /* Base it all on schematic */
            {
                STRFREE( obj->name );
                sprintf( buf, "%s %s", schematic->name, component_list->keywords );
                obj->name = STRALLOC( buf ); 
                STRFREE( obj->short_descr );
                obj->short_descr = STRALLOC( schematic->name );
                sprintf( buf2, obj->description, schematic->name );
                STRFREE( obj->description );
                obj->description = STRALLOC( buf2 ); 
            }      
        }
        /* I know I said above that transferred values were completely ignored. I decided to give them a chance to shine
         * here anyway. It is not the best fix I've ever done, but it worked with adapting my medicine algorithms.
         * -Lajos
         */
        if( schematic->value0_dice != NULL )
        {   
            if( IS_SET( schematic->flags, SCHEMATIC_VALUE0 ) )
                obj->value[0] = UMAX( 0, dice_parse( ch, level + obj->value[0], schematic->value0_dice ) );
            else  
                obj->value[0] = UMAX( 0, dice_parse( ch, level, schematic->value0_dice ) );
        }
        if( schematic->value1_dice != NULL )
        {
            if( IS_SET( schematic->flags, SCHEMATIC_VALUE1 ) )
                obj->value[1] = UMAX( 0, dice_parse( ch, level + obj->value[1], schematic->value1_dice ) );
            else
                obj->value[1] = UMAX( 0, dice_parse( ch, level, schematic->value1_dice ) );
        }
        if( schematic->value2_dice != NULL )
        {
            if( IS_SET( schematic->flags, SCHEMATIC_VALUE2 ) )
                obj->value[2] = UMAX( 0, dice_parse( ch, level + obj->value[2], schematic->value2_dice ) );
            else
                obj->value[2] = UMAX( 0, dice_parse( ch, level, schematic->value2_dice ) );
        }
        if( schematic->value3_dice != NULL )
        {
            if( IS_SET( schematic->flags, SCHEMATIC_VALUE3 ) )
                obj->value[3] = UMAX( 0, dice_parse( ch, level + obj->value[3], schematic->value3_dice ) );
            else
                obj->value[3] = UMAX( 0, dice_parse( ch, level, schematic->value3_dice ) );
        }
        if( schematic->value4_dice != NULL )
        {
            if( IS_SET( schematic->flags, SCHEMATIC_VALUE4 ) )
                obj->value[4] = UMAX( 0, dice_parse( ch, level + obj->value[4], schematic->value4_dice ) );
            else
                obj->value[4] = UMAX( 0, dice_parse( ch, level, schematic->value4_dice ) );
        }
        if( schematic->value5_dice != NULL )
        {
            if( IS_SET( schematic->flags, SCHEMATIC_VALUE5 ) )
                obj->value[5] = UMAX( 0, dice_parse( ch, level + obj->value[5], schematic->value5_dice ) );
            else
                obj->value[5] = UMAX( 0, dice_parse( ch, level, schematic->value5_dice ) );
        }

        /* Time for the combined values OVERRIDE! */
        for( x = 0; x < 6; x++ )
        {
           if( is_combined_value[x] == 1 ) 
               obj->value[x] = combined_values[x];
        }

        /* Now for corrections based on item type, pills, devices, etc */
        switch( obj->item_type )
        {
        default: break;
        case ITEM_PILL:
        case ITEM_POTION: 
             /* Value 1, 2, and 3, here are supposed to be spells so lets look them up */
             obj->value[1] = slot_lookup(obj->value[1]);
             obj->value[2] = slot_lookup(obj->value[2]);
             obj->value[3] = slot_lookup(obj->value[3]);
             break;
        case ITEM_DEVICE:
             /* Value 3 is supposed to be a spell, so lets look that up */
             obj->value[3] = slot_lookup(obj->value[3]);
             break;
        case ITEM_SALVE:
             /* Value 4 and 5 are supposed to be spells, so lets look them up */
             obj->value[4] = slot_lookup(obj->value[4]);
             obj->value[5] = slot_lookup(obj->value[5]);
             break;
        }
    } 
    /* End of core schematics, now for weapons 
     * Schematics look convoluted by comparison don't they?
     * It's not surprising because schematics attempt to be 
     * universal, where the weapons function only handles
     * weapons.
     * -Lajos
     */
    if( weapon != NULL )
    {
        if( IS_SET( weapon->flags, WEAPON_TWOHANDED ) )
            SET_BIT( obj->extra_flags, ITEM_TWO_HANDED );
        if( IS_SET( weapon->flags, WEAPON_AUTOMATIC ) )
            SET_BIT( obj->extra_flags, ITEM_AUTOMATIC );
        obj->item_type = ITEM_WEAPON;
        SET_BIT( obj->wear_flags, ITEM_WIELD );
        SET_BIT( obj->wear_flags, ITEM_TAKE );
        obj->level = level;
        STRFREE( obj->name );
        sprintf( buf, "%s %s %s", component_list->name, weapon->name, component_list->keywords );
        obj->name = STRALLOC( stripclr( buf ) );
        strcpy( buf, component_list->name );
        STRFREE( obj->short_descr );
        obj->short_descr = STRALLOC( buf );       
        sprintf( buf, obj->description, component_list->name );
        STRFREE( obj->description );
        obj->description = STRALLOC( buf );
        obj->value[0] = INIT_WEAPON_CONDITION;      
        obj->value[1] = UMAX(1, dice_parse( ch, level, weapon->lowdice ) );      /* min dmg  */
        obj->value[2] = UMAX(1, dice_parse( ch, level, weapon->highdice ) );      /* max dmg */
        obj->value[3] = weapon->sn;
        if( weapon->max_ammo )
        {
            obj->value[4] = URANGE(0, charge, weapon->max_ammo);
            obj->value[5] = weapon->max_ammo;
        }
        else if( (weapon->requires_ammo || IS_SET(weapon->flags, WEAPON_REQUIRES_AMMO) ) && charge )
            obj->value[4] = charge;
    }

    /* Now for success and failure */
    if ( number_percent( ) > chance )
    {
       if(      weapon && weapon->miss_char ) 
           act( AT_PLAIN, weapon->miss_char, ch, obj, NULL, TO_CHAR );          
       else if( schematic && schematic->misschar )
           act( AT_PLAIN, schematic->misschar, ch, obj, NULL, TO_CHAR);
       else
           act( AT_PLAIN, "Your hasty construction of $p shatters into pieces.", ch, obj, NULL, TO_CHAR );
       if(      weapon && weapon->miss_room )
           act( AT_PLAIN, weapon->miss_room, ch, obj, NULL, TO_ROOM );
       else if( schematic && schematic->missroom )
           act( AT_PLAIN,  schematic->missroom, ch, obj, NULL, TO_ROOM );
       else
           act( AT_PLAIN, "$p falls to pieces in $n's hands.", ch, obj, NULL, TO_ROOM );
       learn_from_failure( ch, component_list->gsn ); 
       extract_obj( obj ); /* After we did all that work to get here too */
       free_component_list( component_list );
       return;
    }
    if( weapon && weapon->hit_char )
       act( AT_PLAIN, weapon->hit_char, ch, obj, NULL, TO_CHAR );
    else if( schematic && schematic->hitchar )
       act( AT_PLAIN, schematic->hitchar, ch, obj, NULL, TO_CHAR );
    else
       act( AT_PLAIN, "You inspect $p for faults and find none.", ch, obj, NULL, TO_CHAR );
    if( weapon && weapon->hit_room )
       act( AT_PLAIN, weapon->hit_room, ch, obj, NULL, TO_ROOM );   
    else if( schematic && schematic->hitroom )
       act( AT_PLAIN, schematic->hitroom, ch, obj, NULL, TO_ROOM );                  
    else
       act( AT_PLAIN, "$n carefully inspects $p and nods with approval.", ch, obj, NULL, TO_ROOM );                                          
    learn_from_success( ch, component_list->gsn );
    obj_to_char( obj, ch );
    free_component_list( component_list );
    return;
}

/* Function necessary to parse arguments for item creation. */
void craft( CHAR_DATA *ch, char *argument )
{
	char arg1[MAX_INPUT_LENGTH], arg2[MAX_INPUT_LENGTH];
	char buf[MAX_STRING_LENGTH];
	COMPONENT_LIST *component_list;
	WEAPON_DATA *weapon;
	OBJ_SCHEMATIC *schematic;
	int option;
	int timer;
        OBJ_INDEX_DATA      *pObjIndex;
	OBJ_DATA *obj;
	int x, sn;
	
	if( ch->dest_buf == NULL )
	{
		ch_printf( ch, "Error arrived in crafting menu. Aborting. Please contact administration.\n\r" );
		ch->substate = SUB_NONE;
		ch->desc->connected = CON_PLAYING;
		return;
	}
	component_list = ch->dest_buf;
	
	switch( ch->substate )
	{
	default:
	case SUB_CRAFTING_MENU:
		if( !is_number(argument) )
		{
		    ch_printf( ch, "Please enter the numeric menu option.\n\r" );
		    splash_crafting_menu( ch );
		    return;
		}
		option = atoi(argument) + SUB_SELECT_WEAPON;
		switch( option )
		{
		default: 
			ch_printf( ch, "That is not a valid option.\n\r" );
			splash_crafting_menu( ch );
			return;
		case SUB_SELECT_WEAPON:
                        ch_printf( ch, "Select weapon to craft, -1 to abort.\n\r" );
			component_list->sn   = -1;
			component_list->type = -1;
			component_list->gsn  = -1;
			ch->substate = SUB_SELECT_WEAPON;
			if( component_list->top_component != 0 )
		   	    release_components( component_list, ch );				
			return;
		case SUB_SELECT_SCHEMATIC:
                        ch_printf( ch, "Select schematic to craft, -1 to abort.\n\r" );
			component_list->sn   = -1;
			component_list->type = -1;
			component_list->gsn  = -1;
			if( component_list->top_component != 0 )
				release_components( component_list, ch );
			ch->substate = SUB_SELECT_SCHEMATIC;
			return;
		case SUB_SELECT_COMPONENTS:
			if( component_list->sn == -1 )
			{
				ch_printf( ch, "With no crafting entry, selecting components is impossible. Select something to craft first.\n\r" );
				return;
			}
			ch->substate = SUB_SELECT_COMPONENTS;
                        if( component_list->type == WEAPON_LIST )
    			    splash_component_list( component_list, weapons_table[component_list->sn]->components, weapons_table[component_list->sn]->top_component, ch );
                        else if( component_list->type == SCHEMATIC_LIST && !IS_SET( schematics_table[component_list->sn]->flags, SCHEMATIC_SECRET) )
                            splash_component_list( component_list, schematics_table[component_list->sn]->components, schematics_table[component_list->sn]->top_component, ch );          
			if( component_list->top_component )
                        {
                            ch_printf( ch, "\n\r" );
 			    splash_chosen_components( component_list, ch );
                        }
                        ch_printf( ch, "Type add <diagram> to unlock secret components.\n\r" );
                        ch_printf( ch, "Type add <workspace> to autofill components from a workspace.\n\r" );
			ch_printf( ch, "Type add <component> to add a component.\n\r" );
			ch_printf( ch, "Type rem <component> to remove a component.\n\r" );
                        ch_printf( ch, "Type list to view chosen components.\n\r" );
                        ch_printf( ch, "Type inv to view your current inventory.\n\r" );
			ch_printf( ch, "Type done when finished.\n\r" );
			return;
		case SUB_SELECT_NAME:
			if( component_list->sn == -1 )
			{
				ch_printf( ch, "You need to pick something to craft before naming it.\n\r" );
				return;
			}
			if( component_list->type == SCHEMATIC_LIST && IS_SET( schematics_table[component_list->sn]->flags, SCHEMATIC_NO_RENAME ) )
			{
				ch_printf( ch, "That object cannot be renamed.\n\r" );
				return;
			}
			ch->substate = SUB_SELECT_NAME;
			ch_printf( ch, "Input item name.\n\r" );
			return;
		case SUB_SELECT_KEYWORDS:
			if( component_list->sn == -1 )
			{
				ch_printf( ch, "You need to pick something to craft first.\n\r" );
				return;
			}
			ch_printf( ch, "Input optional keywords:\n\r" );
			ch->substate = SUB_SELECT_KEYWORDS;
			return;
		case SUB_SELECT_CREATE:
			if( component_list->sn == -1 )
			{
				ch_printf( ch, "You haven't selected anything to craft.\n\r" );
				return;
			}
			if( component_list->type == SCHEMATIC_LIST )
			{
                                if( !IS_SET( schematics_table[component_list->sn]->flags, SCHEMATIC_NO_RENAME )
                                &&  component_list->name[0] == '\0' )
                                {
                                   ch_printf( ch, "You must name the object first.\n\r" );
                                   return;
                                }
                                if( !check_components( component_list, schematics_table[component_list->sn]->components, 
                                    schematics_table[component_list->sn]->top_component, ch ) )
                                    return;
				timer = schematics_table[component_list->sn]->timer;
				if( ch->subclass == SUBCLASS_QUICKWORK )
					timer /= 4;
                                if( IS_IMMORTAL(ch) )
                                        timer = 1;
				add_timer( ch, TIMER_DO_FUN, timer, do_craft_item, 1 );
				sprintf( buf, "You begin to craft a %s", schematics_table[component_list->sn]->name );
				act( AT_PLAIN, buf, ch, NULL, NULL, TO_CHAR );
				sprintf( buf, "$n begins the long process of crafting a %s.", schematics_table[component_list->sn]->name );
				act( AT_PLAIN, buf, ch, NULL, argument , TO_ROOM );
				ch->desc->connected = CON_PLAYING;
				ch->substate = SUB_NONE;
				return;
			}
			else if( component_list->type == WEAPON_LIST )
			{ 
                               if( component_list->name[0] == '\0' )
                               {
                                   ch_printf( ch, "You must name the object first.\n\r" );
                                   return;
                               }
                               if( !check_components( component_list, weapons_table[component_list->sn]->components, 
                                   weapons_table[component_list->sn]->top_component, ch ) )
                                   return;
				timer = weapons_table[component_list->sn]->timer;
				if( ch->subclass == SUBCLASS_QUICKWORK )
					timer /= 4;
                                if( IS_IMMORTAL( ch ) )
                                        timer = 1;
				add_timer( ch, TIMER_DO_FUN, timer, do_craft_weapon, 1 );
				sprintf( buf, "You begin to craft %s", weapons_table[component_list->sn]->name );
				act( AT_PLAIN, buf, ch, NULL, NULL, TO_CHAR );
				sprintf( buf, "$n begins the long process of crafting %s.", weapons_table[component_list->sn]->name );
				act( AT_PLAIN, buf, ch, NULL, argument , TO_ROOM );
				ch->desc->connected = CON_PLAYING;
				ch->substate = SUB_NONE;
				return;
			}
			ch_printf( ch, "You have reached this in error. Contact administration.\n\r" );
			return;
		case SUB_SELECT_ABORT:
			abort_creation( component_list, ch );
			ch->dest_buf = NULL;
			ch_printf( ch, "Crafting wizard aborted.\n\r" );
			ch->substate = SUB_NONE;
			ch->desc->connected = CON_PLAYING;
			return;
                case SUB_SELECT_CREATE_DIAGRAM:
                        if( component_list->type == SCHEMATIC_LIST )
                        {
                                if( !IS_SET( schematics_table[component_list->sn]->flags, SCHEMATIC_NO_RENAME )
                                &&  component_list->name[0] == '\0' )
                                {
                                   ch_printf( ch, "You must name the object first.\n\r" );
                                   return;
                                }
                                if( !check_components( component_list, schematics_table[component_list->sn]->components,
                                    schematics_table[component_list->sn]->top_component, ch ) )
                                    return;
                        }
                        else if( component_list->type == WEAPON_LIST )
                        {
                               if( component_list->name[0] == '\0' )
                               {
                                   ch_printf( ch, "You must name the object first.\n\r" );
                                   return;
                               }
                               if( !check_components( component_list, weapons_table[component_list->sn]->components,
                                   weapons_table[component_list->sn]->top_component, ch ) )
                                   return;

                        }
                        obj = NULL;
                        if ( ( pObjIndex = get_obj_index( 1209 ) ) == NULL )
                        { 
                           send_to_char( "Error, diagram object index does not exist.\n\r", ch );
                           return;
                        }

                        obj = create_object( pObjIndex, ch->top_level );     
                        obj->wear_flags = ITEM_TAKE + ITEM_HOLD;
                        obj->item_type = ITEM_DIAGRAM; 
                        obj->value[0] = component_list->type; 
                        obj->value[1] = component_list->sn;
                        obj->value[2] = component_list->component_enabled; 
                        obj->value[3] = ch->speaking;
                        sprintf( buf, "Diagram %s", stripclr(component_list->name) );
                        STRFREE( obj->name );
                        obj->name = STRALLOC( buf );
                        sprintf( buf, obj->description, component_list->name );
                        STRFREE( obj->description );
                        obj->description = STRALLOC( buf );
                        sprintf( buf, obj->short_descr, component_list->name );
                        STRFREE( obj->short_descr );
                        obj->short_descr = STRALLOC( buf );
                        obj_to_char( obj, ch );
                        ch->dest_buf = NULL;
                        ch->substate = SUB_NONE;
                        ch->desc->connected = CON_PLAYING;
                        abort_creation( component_list, ch );
                        ch_printf( ch, "Crafting wizard aborted, diagram created.\n\r" );
                        return;
                }
                return;
	case SUB_SELECT_WEAPON:
		if( argument[0] == '\0' )
		{
			ch_printf( ch, "Invalid selection, -1 to abort.\n\r" );
			return;
		}
		if( is_number(argument) )
                {
                        sn = atoi(argument);
                        if( sn == -1 )
                        {
                            ch_printf( ch, "Aborted.\n\r" );
                            splash_crafting_menu( ch );
                            ch->substate = SUB_CRAFTING_MENU;
                            return;
                        }
			weapon = get_weapon_by_sn( sn );
                }
		else
			weapon = get_weapon(argument);
		if( weapon == NULL )
		{
			ch_printf( ch, "You must input a valid weapon, or -1 to abort.\n\r" );
			return;
		}
		if( !IS_SET( weapon->flags, WEAPON_CRAFTABLE ) )
		{
			ch_printf( ch, "That weapon is not craftable.\n\r" );
			return;
		}
		/* Alright we got a weapon. */
		if( !IS_NPC(ch) && IS_SET( weapon->flags, WEAPON_WEAPONSMITH ) && ch->subclass != SUBCLASS_WEAPONSMITH )
		{
			send_to_char( "Only a weaponsmith could possibly craft that.\n\r", ch );
			return;
		}
		component_list->gsn = get_weapon_crafting_sn( weapon->sn );
		if( component_list->gsn == -1 )
		{
			ch_printf( ch, "Skill to craft weapon does not exist. Try another weapon.\n\r" );
			return;
		}
		if( !knows_skill( ch, component_list->gsn) )
		{
			ch_printf( ch, "You do not have the skill required to craft that. Try another weapon.\n\r" );
			return;
		}
                if( component_list->gsn != gsn_lightsaber_crafting && component_list->gsn != gsn_doublelightsaber_crafting ) 
                {
                    if( !IS_NPC(ch) && !IS_SET( ch->in_room->room_flags, ROOM_FACTORY ) && ch->subclass != SUBCLASS_JURYRIGGER )
                    {
                       ch_printf( ch, "&RYou need to be in an environment with tools to craft a %s.\n\r", weapon->name );
                       return;
                    }
                }
                else
                {
                   if ( !IS_NPC(ch) && !IS_SET( ch->in_room->room_flags, ROOM_SILENCE ) && ch->subclass != SUBCLASS_JURYRIGGER )
                   {
                       send_to_char( "&RYou need to be in a quiet peaceful place to craft a lightsaber.\n\r", ch);
                       return;
                   }
                }
		component_list->type = WEAPON_LIST;
		component_list->sn   = weapon->sn;
                ch_printf( ch, "You have selected the weapon: %s\n\r", weapon->name );
		ch->substate = SUB_CRAFTING_MENU;
		splash_crafting_menu( ch );
		return;
	case SUB_SELECT_SCHEMATIC:
		if( argument[0] == '\0' )
		{
			ch_printf( ch, "Invalid selection, -1 to abort.\n\r" );
			return;
		}
		if( is_number(argument) )
                {
                        sn = atoi(argument );
                        if( sn == -1 )
                        {
                            ch_printf( ch, "Aborted.\n\r" );
                            splash_crafting_menu( ch );
                            ch->substate = SUB_CRAFTING_MENU;
                            return;
                        }
			schematic = get_schematic_by_sn( atoi(argument) );
                }
		else
			schematic = get_schematic(argument);
		if( schematic == NULL )
		{
			ch_printf( ch, "You must input a valid schematic or -1 to abort.\n\r" );
			return;
		}
		if( !IS_SET( schematic->flags, SCHEMATIC_CRAFTABLE ) )
		{
			ch_printf( ch, "That schematic is not craftable.\n\r" );
			return;
		}		
		/* Alright we got a schematic. */     
		if( IS_SET( schematic->flags, SCHEMATIC_TAILOR ) && ch->subclass != SUBCLASS_TAILOR )
		{
			send_to_char( "Only a tailor has the refined skills to craft that.\n\r", ch );
			return;
		}

		component_list->gsn = get_crafting_sn( schematic->sn );
		if( component_list->gsn == -1 )
		{
			ch_printf( ch, "Skill to craft schematic does not exist. Try another schematic.\n\r" );
			return;
		}
		if( !knows_skill( ch, component_list->gsn) )
		{
			component_list->gsn = get_juryrig_sn( component_list->gsn );
			if( !knows_skill( ch, component_list->gsn) )
			{
				ch_printf( ch, "You do not have the skill required to craft that. Try another schematic.\n\r" );
				return;
			}
		}
                if( !IS_NPC(ch) && !IS_SET( ch->in_room->room_flags, ROOM_FACTORY ) && ch->subclass != SUBCLASS_JURYRIGGER )
                {
                   ch_printf( ch, "&RYou need to be in an environment with tools to craft %s.\n\r", schematic->name );
                   return;
                }
		component_list->type = SCHEMATIC_LIST;
		component_list->sn   = schematic->sn;
		ch->substate = SUB_CRAFTING_MENU;
                ch_printf( ch, "You have selected schematic: %s\n\r", IS_SET( schematic->flags, SCHEMATIC_SECRET ) ? "Unknown"
                                                                                                               : schematic->name );
		splash_crafting_menu( ch );
		return;
	case SUB_SELECT_COMPONENTS:
		argument = one_argument(argument, arg1 );
	        if( !str_cmp(arg1, "done" ) )
		{
			ch_printf( ch, "Done.\n\r" );
			splash_crafting_menu(ch );
			ch->substate = SUB_CRAFTING_MENU;
			return;
		}
                if( !str_cmp( arg1, "list" ) )
                {
                   if( component_list->top_component ) 
                   {
                       splash_chosen_components( component_list, ch );
                       return;
                   }
                   ch_printf( ch, "Input some components first.\n\r" );
                   return;
                }
                if( !str_cmp( arg1, "inv" ) )
                {
                   do_inventory( ch, "" ); 
                   return; 
                }
	        if( !argument || argument[0] == '\0' )
		{
			ch_printf( ch, "Valid commands are: add, remove, list, inv and done.\n\r" );
			return;
		}
		if( !str_cmp(arg1, "add" ) )
		{
			obj = get_obj_carry( ch, argument );
			if( obj == NULL )
			{
				ch_printf( ch, "You do not have that item.\n\r" );
				return;
			}
                        switch( obj->item_type )
                        {
                        default:
                           if( component_list->type == WEAPON_LIST )
                           {
    			       if( is_valid_component( component_list, weapons_table[component_list->sn]->components, 
                                                                       weapons_table[component_list->sn]->top_component, obj ) )
    			       {
			    	   ch_printf( ch, "Done.\n\r" );
			           return;
			       }
			       else
			       {
			 	  ch_printf( ch, "That object is not a valid component.\n\r" );
			 	  return;
			       }
                           }
                           else if( component_list->type == SCHEMATIC_LIST )
                           {
                               if( is_valid_component( component_list, schematics_table[component_list->sn]->components,
                                                                       schematics_table[component_list->sn]->top_component, obj ) )
                               {
                                   ch_printf( ch, "Done.\n\r" );
                                   return;
                               }
                               else
                               {
                                  ch_printf( ch, "That object is not a valid component.\n\r" );
                                  return;
                               }
                           }
                           break;
                        case ITEM_DIAGRAM:
                           if( component_list->type != obj->value[0] ) 
                           {
                               ch_printf( ch, "Type mismatch, this is a %s diagram.\n\r", obj->value[0] == WEAPON_LIST ? "Weapon" : "Schematic" );
                               return;
                           }
                           if( component_list->sn   != obj->value[1] )
                           {
                               ch_printf( ch, "Type mismatch, this diagram does not apply to this object.\n\r" );
                               return;
                           }
                           if( !knows_language( ch, obj->value[3], ch ) )
                           {
                               ch_printf( ch, "You can't decipher the diagram.\n\r" );
                               return;
                           }
                           SET_BIT( component_list->component_enabled, obj->value[2] );
                           ch_printf( ch, "Done.\n\r" ); 
                           if( obj->value[5] > 0 ) 
                           {
                              separate_obj( obj );
                              obj->value[5]--;
                              if( obj->value[5] == 0 ) /* Diagram is used up */
                              {
                                  ch_printf( ch, "%s crumbles into dust.\n\r", obj->short_descr );
                                  extract_obj( obj );
                              }
                           }
                           break;
                       case ITEM_WORKSPACE: 
                           separate_obj( obj );
                           if( component_list->type == WEAPON_LIST )
                               add_workspace_components( component_list, ch, weapons_table[component_list->sn]->components, 
                                                                             weapons_table[component_list->sn]->top_component, obj );
                           else if(component_list->type == SCHEMATIC_LIST ) 
                               add_workspace_components( component_list, ch, schematics_table[component_list->sn]->components, 
                                                                             schematics_table[component_list->sn]->top_component, obj );
                           if( component_list->workspace )
                               obj_to_char( component_list->workspace, ch );
                           component_list->workspace = obj;
                           obj_from_char( obj );
                           ch_printf( ch, "Done.\n\r" );
                           break;
                       }
                       return;
		}
		if( !str_cmp(arg1, "rem") )
		{
			for( x = 0; x < component_list->top_component; x++ )
			{
                                if( nifty_is_name( argument, component_list->components[x]->name ) )
                                { 
                                        remove_component_list( component_list, x, ch );
                                        ch_printf( ch, "Done.\n\r" );
                                        return;
                                }
			}
                        for( x = 0; x < component_list->top_component; x++ )
                        {
                                if( nifty_is_name_prefix( argument, component_list->components[x]->name ) )
                                {
                                        remove_component_list( component_list, x, ch );
                                        ch_printf( ch, "Done.\n\r" );
                                        return;
                                }
                        }
			ch_printf( ch, "That item is not a component.\n\r" );
			return;
		}
		return;
	case SUB_SELECT_NAME:
		if( argument[0] == '\0' )
		{
			ch_printf( ch, "You need to input at least one character.\n\r" );
			return;
		}
		strcpy(component_list->name, argument );
                smash_tilde( component_list->name );
		splash_crafting_menu(ch);
		ch->substate = SUB_CRAFTING_MENU;
		return;
	case SUB_SELECT_KEYWORDS:
		if( argument[0] == '\0' )
		{
			ch_printf( ch, "Input at least one keyword.\n\r" );
			return;
		}
		strcpy(component_list->keywords, stripclr( argument)  );
                smash_tilde( component_list->keywords );
		ch->substate = SUB_CRAFTING_MENU;
		splash_crafting_menu(ch);
		return;
	case SUB_TIMER_DO_ABORT:
		ch->substate = SUB_NONE;
		ch->desc->connected = CON_PLAYING;
		ch_printf( ch, "You are interrupted and fail to finish your work.\n\r" );
		ch->dest_buf   = NULL;
		abort_creation( component_list, ch );
		break;
	}
	return;
}

void do_craft_menu( CHAR_DATA *ch, char *argument )
{
	COMPONENT_LIST *component_list;
    
        if( IS_NPC(ch) )
            return;
	
	CREATE( component_list, COMPONENT_LIST, 1 );
	component_list->type     = -1;
	component_list->sn       = -1;
	component_list->gsn      = -1;
        component_list->name[0]     = '\0';
        component_list->keywords[0] = '\0';
        component_list->workspace = NULL;
	ch->dest_buf = component_list; /* The important part of the crafting wizard. */
	ch->desc->connected = CON_CRAFTING;
	ch->substate = SUB_CRAFTING_MENU; /* Default menu */
	splash_crafting_menu( ch );
}

void splash_weapon_menu( CHAR_DATA *ch )
{
	int loop;
	
	for( loop = 0; loop < top_weapon; loop++ )
	{
		if( loop % 4 == 0 )
			ch_printf( ch, "\n\r");
		ch_printf( ch, "&w%2d&w&z)&w %-14s ", weapons_table[loop]->sn, weapons_table[loop]->name );
	}	
}

void splash_schematic_menu( CHAR_DATA *ch )
{
	int loop;
	
	for( loop = 0; loop < top_schematic; loop++ )
	{
		if( loop % 4 == 0 )
			ch_printf( ch, "\n\r" );
		ch_printf( ch, "&w%3d&w&z)&w %-14s ", schematics_table[loop]->sn, 
			IS_SET( schematics_table[loop]->flags, SCHEMATIC_SECRET ) ? "Unknown" 
                                                                                  : schematics_table[loop]->name );
	}
}

char * const crafting_menu[] =
{
	"Weapon", "Schematic", "Components", "Name", "Extra Keywords", "Create", "Abort", "Create Diagram"
};

void splash_crafting_menu( CHAR_DATA *ch )
{
    COMPONENT_LIST *component_list;
    int type;
    char buf[MAX_STRING_LENGTH];

    component_list = ch->dest_buf;
    if( component_list != NULL )
    {
        type = component_list->type;
        sprintf( buf, "%s",   type == WEAPON_LIST ? weapons_table[component_list->sn]->name
                                                  : type == SCHEMATIC_LIST ? 
        IS_SET( schematics_table[component_list->sn]->flags, SCHEMATIC_SECRET) ? "Unknown" 
                                                                               : schematics_table[component_list->sn]->name
                                                                           : "" );
    }
    else
        type = -1;  
    if( type == WEAPON_LIST )  
        ch_printf( ch, "&w%2d&w&z) Weapon&w:%s\n\r", 0, buf );
    else
        ch_printf( ch, "&w%2d&w&z)&w Weapon\n\r",  0 );
    if( type == SCHEMATIC_LIST )
        ch_printf( ch, "&w%2d&w&z) Schematic&w: %s\n\r", 1, buf );
    else
        ch_printf( ch, "&w%2d&w&z)&w Schematic\n\r", 1 );
    if( component_list != NULL && component_list->top_component )
        ch_printf( ch, "&w%2d&w&z) # of Components&w: %d\n\r", 2,  component_list->top_component );   
    else
        ch_printf( ch, "&w%2d&w&z)&w Components\n\r", 2 );
    if( component_list != NULL && component_list->name[0] != '\0' )
        ch_printf( ch, "&w%2d&w&z) Name&w: %s\n\r", 3, component_list->name );
    else
        ch_printf( ch, "&w%2d&w&z)&w Name\n\r", 3 );
    if( component_list != NULL && component_list->keywords[0] != '\0' )
        ch_printf( ch, "&w%2d&w&z) Keywords&w: %s\n\r", 4, component_list->keywords );
    else
        ch_printf( ch, "&w%2d&w&z)&w Keywords\n\r", 4);
    ch_printf( ch, "&w%2d&w&z)&w Create\n\r", 5 );
    ch_printf( ch, "&w%2d&w&z)&w Abort\n\r", 6 ); 
    ch_printf( ch, "&w%2d&w&z)&w Create Diagram\n\r", 7 );
}

void splash_component_list( COMPONENT_LIST *component_list, COMPONENT_DATA *test_components[MAX_COMPONENT], sh_int top_component, CHAR_DATA *ch )
{
	int x, y;
	char buf[MAX_STRING_LENGTH], buf2[MAX_STRING_LENGTH];
	OBJ_INDEX_DATA *component;

	ch_printf( ch, "&wComponents Required:&z\n\r" );
        send_divider( ch );
        x = y = 0;
	for( ; x < top_component; x++ )
	{
		if( y && y % 2 == 0 )
			ch_printf( ch, "\n\r" );
		if( !IS_SET( test_components[x]->flags, COMPONENT_SECRET ) || IS_SET( component_list->component_enabled, (1 << x ) ))
		{
			if( test_components[x]->type == COMPONENT_OBJ_TYPE )
				strcpy( buf, o_types[test_components[x]->sn] ); 
			else
			{
				component = get_obj_index( test_components[x]->sn );
				if( !component )
					strcpy( buf, "Invalid Object." );
				else
					strcpy( buf, component->short_descr );
			}
		}
		else
			continue;
		ch_printf( ch, "&w&z[&w%2d&w&z)&w %14s %10s %14s &w&z]&w ", y, buf, 
			IS_SET( test_components[x]->flags, COMPONENT_REQUIRED)       ? "&w&z(&wRequired&z)&w"
																		 : "",
			IS_SET( test_components[x]->flags, COMPONENT_NOT_CONSUMED )  ? "&w&z(&wNot Consumed&z)&w"
																		 : "" );
                y++;
	}
        ch_printf( ch, "\n\r" );
}
	
void splash_chosen_components( COMPONENT_LIST *component_list, CHAR_DATA *ch )
{
	int x;
	
	ch_printf( ch, "&wChosen Components&z\n\r" );
        send_divider( ch );	
	for( x = 0; x < component_list->top_component; x++ )
	{
		if( x && x % 3 == 0 )
			ch_printf( ch, "\n\r" );
		ch_printf( ch, "&w&z[&w%2d&w&z)&w %14s &w&z]", x, component_list->components[x]->short_descr );
	}
        ch_printf( ch, "\n\r" );
}

bool check_components( COMPONENT_LIST *component_list, COMPONENT_DATA *test_components[MAX_COMPONENT], sh_int top_component, CHAR_DATA *ch )
{
	int x, y;
	bool components_met[MAX_COMPONENT];
	OBJ_INDEX_DATA *component;
	
	for( x = 0; x < top_component; x++ )
		components_met[x] = FALSE;

	for( x = 0; x < top_component; x++ )
	{
		if( IS_SET( test_components[x]->flags, COMPONENT_REQUIRED ) )
		{
			for( y = 0; y < component_list->top_component; y++ )
			{
			   if( test_components[x] == component_list->data[y] )
			   {
				   components_met[x] = TRUE;
				   break;
			   }
			}
		}
		else
			components_met[x] = TRUE; /* It's not required so it shouldn't matter. */
	}

	for( x = 0; x < top_component; x++ )
	{
		if( components_met[x] == FALSE && IS_SET( test_components[x]->flags, COMPONENT_REQUIRED ) )
		{
			if( IS_SET( test_components[x]->flags, COMPONENT_SECRET ) )
			{
				send_to_char("You're missing something, but you're not quite sure what.\n\r", ch );
				return FALSE;
			}
			switch( test_components[x]->type )
			{
			default:
			case COMPONENT_OBJ_TYPE:
				if( test_components[x]->sn <= MAX_ITEM_TYPE && test_components[x]->sn >= 0 )
					ch_printf( ch, "%s is required to create this object.\n\r", o_types[test_components[x]->sn] );
				else
					ch_printf( ch, "Something is required to create this that doesn't exist. Contact administration.\n\r" );
				break;
			case COMPONENT_OBJ_VNUM:
				component = get_obj_index( test_components[x]->sn );
				if( component )
					ch_printf( ch, "%s is required to create this object.\n\r", component->short_descr );
				else
					ch_printf( ch, "Something is required to create this that doesn't exist. Contact administration.\n\r"  );
				break;
			}
			return FALSE;
		}
	}
	return TRUE;
}

bool is_valid_component( COMPONENT_LIST *component_list, COMPONENT_DATA *test_components[MAX_COMPONENT], sh_int top_component, OBJ_DATA *obj )
{
	int x, y;
	bool found = FALSE;
	LIQUID_DATA *liquid;
	
	for( x = 0; x < top_component; x++ )
	{
		switch( test_components[x]->type )
		{
		case COMPONENT_OBJ_TYPE:
			found = FALSE;
			if( test_components[x]->sn == obj->item_type )
			{
				found = TRUE;
				/* got a hit */
                                if( component_list->top_component )
                                {
  				   for( y = 0; y < component_list->top_component; y++ )
				   {
					if( component_list->data[y] == test_components[x] )
					{
						found = FALSE;
					    break; /* We got this one. Neeeext */
					}
				   }
                                } 
			}
                        break;
		case COMPONENT_OBJ_VNUM:
			found = FALSE;
			if( test_components[x]->sn == obj->pIndexData->vnum )
			{
				found = TRUE; /* got a hit */
                                if( component_list->top_component )
                                {
 				   for( y = 0; y < component_list->top_component; y++ )
			 	   {
					if( component_list->data[y] == test_components[x] )
					{
						found = FALSE;
						break;
					}
				   }
                                } 
			}
                        break;
		}
                 /* Check for a false positive */
                if( found && IS_SET( test_components[x]->flags, COMPONENT_LIQUID ) )
                {
	            if( obj->item_type != ITEM_DRINK_CON ) 
                    {
                        bug( "is_valid_component: liquid assigned to non-drinkcon, Type: %s ID: %d",
                              component_list->type == WEAPON_LIST ? "Weapon"
                                                                  : "Schematic", component_list->sn );
                        found = FALSE;
                    }
                    else
                    {
                        if( obj->value[1] <= 0 ) /* Empty drink con */
                            found = FALSE;
                        liquid = get_liq_index( obj->value[2] );
                        if( liquid == NULL )
                            found = FALSE;
                        else
                        {
                            if( IS_SET( test_components[x]->flags, COMPONENT_ALCOHOL ) 
                            &&  liquid->mod[COND_DRUNK] < 2 )
                                found = FALSE;
                            if( IS_SET( test_components[x]->flags, COMPONENT_NOT_ALCOHOL ) 
                            &&  liquid->mod[COND_DRUNK] > 0 )
                                found = FALSE;
                        }
                    }
                 }
               
		if( found ) 
		{
                    add_component_list( component_list, test_components[x], obj );
                    if( !IS_SET( component_list->component_enabled, ( 1 << x ) ) )
                         SET_BIT( component_list->component_enabled, (1 << x ) );
  		    return TRUE;
		}
		switch( test_components[x]->atype ) /* Now the alternates */
		{
		case COMPONENT_OBJ_TYPE:
			found = FALSE;
			if( test_components[x]->asn == obj->item_type )
			{
				found = TRUE;
				/* got a hit */
                                if( component_list->top_component )
                                {
				   for( y = 0; y < component_list->top_component; y++ )
			 	   {
					if( component_list->data[y] == test_components[x] )
					{
					    found = FALSE;
					    break; /* We got this one. Neeeext */
					}
				   }
                                } 
			}
                        break;
		case COMPONENT_OBJ_VNUM:
			found = FALSE;
			if( test_components[x]->asn == obj->pIndexData->vnum )
			{
				found = TRUE; /* got a hit */
                                if( component_list->top_component )
                                {
				   for( y = 0; y < component_list->top_component; y++ )
				   {
					if( component_list->data[y] == test_components[x] )
					{
						found = FALSE;
						break;
					}
				   }
                                }
			}
                        break;
		}
                /* Check for a false positive */
                if( found && IS_SET( test_components[x]->flags, COMPONENT_LIQUID ) )
                {
	            if( obj->item_type != ITEM_DRINK_CON ) 
                    {
                        bug( "is_valid_component: liquid assigned to non-drinkcon, Type: %s ID: %d",
                              component_list->type == WEAPON_LIST ? "Weapon"
                                                                  : "Schematic", component_list->sn );
                        found = FALSE;
                    }
                    else
                    {
                        if( obj->value[1] <= 0 ) /* Empty drink con */
                            found = FALSE;
                        liquid = get_liq_index( obj->value[2] );
                        if( liquid == NULL )
                            found = FALSE;
                        else
                        {
                            if( IS_SET( test_components[x]->flags, COMPONENT_ALCOHOL ) 
                            &&  liquid->mod[COND_DRUNK] < 2 )
                                found = FALSE;
                            if( IS_SET( test_components[x]->flags, COMPONENT_NOT_ALCOHOL ) 
                            &&  liquid->mod[COND_DRUNK] > 0 )
                                found = FALSE;
                        }
                    }
                 }
 
		if( found ) 
		{
			add_component_list( component_list, test_components[x], obj );
                        if( !IS_SET( component_list->component_enabled, ( 1 << x ) ) )
                             SET_BIT( component_list->component_enabled, (1 << x ) );
			return TRUE;
		}
	}
	return FALSE;
}

void add_component_list( COMPONENT_LIST *component_list, COMPONENT_DATA *component, OBJ_DATA *obj )
{
	separate_obj( obj );
	obj_from_char( obj );
	component_list->data[component_list->top_component] = component;
	component_list->components[component_list->top_component] = obj;
	component_list->top_component++;
}

void remove_component_list( COMPONENT_LIST *component_list, sh_int sn, CHAR_DATA *ch )
{
	int swap = sn;
	int x    = sn+1;
        OBJ_DATA *obj;

	obj = component_list->components[sn];
        obj_to_char( obj, ch );

	for( ; x < component_list->top_component; x++ )
	{
		component_list->components[swap] = component_list->components[x];
		component_list->data[swap]       = component_list->data[x];
		swap++;
	}
	component_list->top_component--;
	component_list->data[component_list->top_component] = NULL;
	component_list->components[component_list->top_component] = NULL;
	return;
}

void show_weapon_components( WEAPON_DATA *weapon, CHAR_DATA *ch )
{
   ch_printf( ch, "&w&zComponent data for&w: %s&z\n\r", weapon->name );
   send_divider( ch );
   show_component_data( weapon->components, weapon->top_component, ch );
   return;
}

void show_schematic_components( OBJ_SCHEMATIC *schematic, CHAR_DATA *ch )
{
   if( IS_SET( schematic->flags, SCHEMATIC_SECRET ) )
   {
       ch_printf( ch, "Unknown schematic.\n\r" );
       return;
   }
   ch_printf( ch, "&w&zComponent data for&w: %s\n\r&w&z", schematic->name );
   send_divider( ch );
   show_component_data( schematic->components, schematic->top_component, ch );
   return;
}

void send_divider( CHAR_DATA *ch )
{
   ch_printf( ch, "------------------------------------------------------------&w\n\r" );
   return;
}
   
void show_component_data( COMPONENT_DATA *components[MAX_COMPONENT], sh_int top_component, CHAR_DATA *ch )
{
   int x, y;
   OBJ_INDEX_DATA *obj;
   
   x = y = 0;

   for( ; x < top_component; x++ )
   {
      if( IS_SET( components[x]->flags, COMPONENT_SECRET ) )
          continue;
      ch_printf( ch, "&w&zComponent %2d&w: %s %s %s %s\n\r", y,  
         IS_SET( components[x]->flags, COMPONENT_REQUIRED )     ? "&w&z(&wRequired&z)&w"
                                                                : "",
         IS_SET( components[x]->flags, COMPONENT_NOT_CONSUMED ) ? "&w&z(&wNot Consumed&z)&w"
                                                                : "", 
         IS_SET( components[x]->flags, COMPONENT_LIQUID )       ? "&w&z(&wLiquid&z)&w" 
                                                                : "",
         IS_SET( components[x]->flags, COMPONENT_ALCOHOL )      ? "&w&z(&wAlcohol&z)&w" 
                                                                : IS_SET( components[x]->flags, COMPONENT_NOT_ALCOHOL )  ? "&w&z(&wNot Alcohol&w)&w"
                                                                                                                         : "" );

      y++;
      if( components[x]->type == COMPONENT_OBJ_TYPE )
      {
         if( components[x]->sn <= MAX_ITEM_TYPE && components[x]->sn >= 0)
             ch_printf( ch, "&w&zObject Type&w: %s\n\r", o_types[components[x]->sn] );
         else
             ch_printf( ch, "&w&zObject Type&w: Invalid\n\r" );
      }
      else
      {
         obj = get_obj_index( components[x]->sn );
         if( obj )
            ch_printf( ch, "&w&zObject&w: &w%s\n\r", obj->short_descr );
         else
            ch_printf( ch, "&w&zObject&w: Invalid\n\r" );
      }
      if( components[x]->asn != -1 ) /* -1 is automatically invalid, don't bother showing morts */
      {
         if( components[x]->atype == COMPONENT_OBJ_TYPE )
         {
              if( components[x]->asn <= MAX_ITEM_TYPE && components[x]->asn >= 0 && components[x]->asn < MAX_ITEM_TYPE)
                  ch_printf( ch, "&w&zObject Type&w: %s\n\r", o_types[components[x]->asn] );
              else
                  ch_printf( ch, "&w&zObject Type&w: Invalid\n\r" );
         }
         else
         {
            obj = get_obj_index( components[x]->asn );
            if( obj )
               ch_printf( ch, "&w&zObject&w: %s\n\r", obj->short_descr );
            else
               ch_printf( ch, "&w&zObject&w: Invalid\n\r" );
         }   
      }
      ch_printf( ch, "\n\r" );
   }
}
                                                            
void do_schematic_info( CHAR_DATA *ch, char *argument )
{
   int sn;
   bool list = TRUE;
   OBJ_SCHEMATIC *schematic;
   char arg1[MAX_INPUT_LENGTH];
   OBJ_INDEX_DATA *obj;


   if( argument && argument[0] != '\0' )
   {
      if( is_number( argument ) )
      {
         if( (schematic = get_schematic_by_sn( atoi(argument) )) != NULL )
             list = FALSE;
      }
      else if( (schematic = get_schematic( argument )) != NULL)
         list = FALSE;
   }
   if( list )
   {
      ch_printf( ch, "&w&zC&w = &zCraftable &w:&z N&w = &zName\n\r" );
      for( sn = 0; sn < top_schematic; sn++)
      {
        if( sn % 2 == 0 )
           ch_printf( ch, "\n\r" );

        ch_printf(ch, "&w&z[ID&w: %3d &zC&w: %3s &zN&w: %-20s&z] ", schematics_table[sn]->sn,
                  IS_SET( schematics_table[sn]->flags, SCHEMATIC_CRAFTABLE ) ? "Yes" : "No", 
                  IS_SET( schematics_table[sn]->flags, SCHEMATIC_SECRET )    ? "Unknown"
                                                                             : schematics_table[sn]->name );
      }
      ch_printf( ch, "\n\r" );
      return;
   }
   if( IS_SET( schematic->flags, SCHEMATIC_SECRET ) )
   {
      ch_printf( ch, "&w&zUnknown schematic.&w\n\r" );
      return;
   }
   ch_printf(ch, "&w&zSchematic Name&w: %s\n\r", schematic->name );
   ch_printf(ch, "&w&zID&w: %3d &zItem Type&w: %s &zCraftable&w: %3s \n\r", schematic->sn, 
            ( schematic->type >= 0 && schematic->type <= MAX_ITEM_TYPE ) ? o_types[schematic->type] 
                                                                         : "Invalid type", 
                         IS_SET( schematic->flags, SCHEMATIC_CRAFTABLE ) ? "Yes"                                                                                                                                                       
                                                                         : "No" );
   ch_printf( ch, "&w&zWearlocs&w: %s\n\r", flag_string( schematic->wear_flags, w_flags ) );
   ch_printf( ch, "&w&zLayers&w:   %s\n\r", flag_string( schematic->layer, l_flags ) );
   if( IS_SET( schematic->flags, SCHEMATIC_CRAFTABLE ) && schematic->top_component )
       show_schematic_components( schematic, ch );
}

void do_salvage( CHAR_DATA *ch, char *argument)
{
   int chance;
   bool checktool;
   OBJ_DATA *obj;
   OBJ_DATA *salvage;
   OBJ_DATA *next_obj;

   int obj_weight = 0;

   checktool = FALSE;

   if(IS_NPC(ch))
   {
      send_to_char("And just what do you think your doing?.\n\r", ch );
      return;
   }

   switch(ch->substate)
   {
   default:
   if (!IS_SET(ch->in_room->room_flags, ROOM_FACTORY))
   {
      send_to_char("&RYou need to be in a factory or workshop to do that.&w\n\r", ch );
      return;
   }
   for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
   {
      if (obj->item_type == ITEM_TOOLKIT)
         checktool = TRUE;
   }
   if (!checktool)
   {
      send_to_char("&RYou'll need a well stocked tool kit to take anything apart.&w\n\r", ch );
      return;
   }

   if ( ( obj = get_obj_carry( ch, argument ) ) == NULL )
   {
      send_to_char("&RYou do not have that item.&w\n\r", ch );
      return;
   }
   else
   {
      if( obj->item_type == ITEM_CONTAINER || obj->item_type == ITEM_HOLSTER 
       || obj->item_type == ITEM_DRINK_CON || obj->item_type == ITEM_SPEED_LOADER 
       || obj->item_type == ITEM_GRENADE_LAUNCHER )
      {
         send_to_char("&RTaking that apart would serve no purpose, it has no salvageable parts.&w\n\r", ch );
         return;
      }
      if( !obj->first_content )
      {
         send_to_char("&RTaking that apart would serve no purpose, it has no salvageable parts.&w\n\r", ch );
         return;
      }
   }
   chance = get_skill_percent(ch, gsn_salvage);

   if (number_percent() < chance)
   {
      obj_weight = get_obj_weight( obj );

      act( AT_PLAIN, "You begin to carefully deconstruct $p.", ch, obj, NULL, TO_CHAR );
      act( AT_PLAIN, "$n begins to carefully deconstruct $p.", ch, obj, NULL , TO_ROOM );
      if(IS_IMMORTAL(ch))
         add_timer(ch , TIMER_DO_FUN, 1, do_salvage, 1);
      else if (ch->subclass == SUBCLASS_QUICKWORK )
         add_timer ( ch , TIMER_DO_FUN , obj->weight/4 , do_salvage , 1 );
      else
         add_timer ( ch , TIMER_DO_FUN , obj->weight , do_salvage , 1 );
      ch->dest_buf   = str_dup(argument);
      return;
   }
   else
   {
      send_to_char( "&RYou can't figure out where to begin, but you could always smash it open.&w\n\r", ch );
      return;
   }
   case 1:
       checktool = FALSE;
       
       for ( obj = ch->last_carrying; obj; obj = obj->prev_content )
       {
          if(obj->item_type == ITEM_TOOLKIT)
             checktool = TRUE;
       }
       
       if( !checktool ) 
       {
           send_to_char( "You seem to have misplaced your tool kit.", ch );
           DISPOSE( ch->dest_buf );
           return;
       }
       
       if ( ( obj = get_obj_carry( ch, ch->dest_buf ) ) == NULL )
       {
           send_to_char("&RYou do not have that item.&w\n\r", ch );
           DISPOSE(ch->dest_buf);
           return;
       }
       
       act( AT_PLAIN, "You finish taking $p apart and check for undamaged components.", ch, obj, NULL, TO_CHAR );
       act( AT_PLAIN, "$n finishes taking $p apart and checks for undamaged components.", ch, obj, NULL, TO_ROOM );
       for( salvage = obj->first_content; salvage != NULL; salvage = next_obj )
       {
           next_obj = salvage->next_content; 
           chance = get_skill_percent(ch, gsn_salvage);
           chance = UMIN( chance, 85 );
           
           if( number_percent() > chance )
           {
               obj_from_obj( salvage );
               extract_obj( salvage );
               learn_from_failure( ch, gsn_salvage );
           }
           else
           {
               obj_from_obj( salvage );
               obj_to_char( salvage, ch );
               act( AT_PLAIN, "You carefully recover $p from $P.", ch, salvage, obj, TO_CHAR );
               act( AT_PLAIN, "$n carefully recovers $p from $P.", ch, salvage, obj, TO_ROOM );
               learn_from_success( ch, gsn_salvage );
           }
       }
       
       extract_obj( obj );
       DISPOSE(ch->dest_buf);
       return;
       
   case SUB_TIMER_DO_ABORT:
        DISPOSE( ch->dest_buf );
        ch->substate = SUB_NONE;
        send_to_char("&RYou are interupted and fail to finish your work.\n\r", ch);
        return;
    }
}

void showaffect_schematic( CHAR_DATA *ch, CAFFECT *paf )
{
    char buf[MAX_STRING_LENGTH];
    int bits = 0;

    if( ch == NULL || IS_NPC(ch) )
        return; 
    if( !IS_IMMORTAL(ch) )
        return; 

    if ( !paf )
       return;

    bits = atoi(paf->modifier);
    if ( paf->location != APPLY_NONE && paf->modifier != 0 )
    {
       switch( paf->location )
       {
       default:
           sprintf( buf, "&w&zAffects &B%s &zby &B%s&w.\n\r",
                    affect_loc_name( paf->location ), paf->modifier );
           break;
       case APPLY_AFFECT:
           sprintf( buf, "&w&zAffects &B%s &zby &B%s&z: &B%s.\n\r", affect_loc_name( paf->location ), paf->modifier, 
                    flag_string( bits, a_flags ) );
           break;
       case APPLY_WEAPONSPELL:
       case APPLY_WEARSPELL:
       case APPLY_REMOVESPELL:
           sprintf( buf, "&w&zAffects &B%s &zby &B%s&z: &B%s.\n\r", affect_loc_name( paf->location ), paf->modifier, 
                    IS_VALID_SN( bits) ? skill_table[bits]->name  
                                       : "unknown" ); 
           break;
        case APPLY_RESISTANT:
        case APPLY_IMMUNE:
        case APPLY_SUSCEPTIBLE:
            sprintf( buf, "&w&zAffects &B%s &zby &B%s&z: &B%s.\n\r", affect_loc_name( paf->location ), paf->modifier, 
                     flag_string( bits, ris_flags ) );
            break;
        }
        send_to_char( buf, ch );
    }
}

void do_find_schematic( CHAR_DATA *ch, char *argument )
{
   int sn;
   char arg1[MAX_INPUT_LENGTH];
   char arg2[MAX_INPUT_LENGTH];
   int mode = 0; 
   int found = 0;
   int value = 0;
   int x     = 0;

   strcpy( arg2, argument );

   argument = one_argument( argument, arg1 );

   if( arg1[0] == '\0' )
   {
      send_to_char("&w&zSyntax&w: find_schematic <wearloc/layer/type> <argument>\n\r", ch );
      send_to_char("&w&zSyntax&w: find_schematic <term>\n\r", ch );
      return;
   }

   if(!str_cmp(arg1, "wearloc") )
      mode = 1;
   else if(!str_cmp(arg1, "layer") )
      mode = 2;
   else if(!str_cmp(arg1, "type") )
      mode = 3;
   else
      mode = 0;

   if( argument && argument[0] == '\0' && mode != 0 )
   {
      send_to_char("Syntax: find_schematic <wearloc/layer/type> <argument>\n\r", ch );
      send_to_char("Syntax: find_schematic <term>\n\r", ch );
      return;
   }   

   /* Search by prefix */
   if( mode == 0 )
   {
       ch_printf( ch, "&w&zC&w = &zCraftable &w:&z N&w = &zName\n\r" );
       for( sn = 0; sn < top_schematic; sn++)
       {
          if( arg2[0] == schematics_table[sn]->name[0] && !str_prefix( arg2, schematics_table[sn]->name ) 
          && !IS_SET( schematics_table[sn]->flags, SCHEMATIC_SECRET ) )
          {
             found++;
             ch_printf(ch, "&w&z[ID&w: %3d &zC&w: %3s &zN&w: %-20s&z] ", schematics_table[sn]->sn,
                       IS_SET( schematics_table[sn]->flags, SCHEMATIC_CRAFTABLE ) ? "Yes" : "No",
                       IS_SET( schematics_table[sn]->flags, SCHEMATIC_SECRET )    ? "Unknown"
                                                                                  : schematics_table[sn]->name );
             if( found % 2 == 0 )
                 ch_printf( ch, "\n\r" );

          }
      }
      if( found == 0 )
         ch_printf( ch, "\n\rNo matching entries found.\n\r" );
      else
         ch_printf( ch, "\n\r%d matching entries found.\n\r", found );
      return;
   }

   /* Search by wearloc */
   if( mode == 1 )
   {
      value = get_wflag(argument);
      if( value < 0 || value > 31 )
      {
          ch_printf( ch, "Unknown wearloc.\n\r" );
          return;
      }
      ch_printf( ch, "&w&zC&w = &zCraftable &w:&z N&w = &zName\n\r" );
      for( sn = 0; sn < top_schematic; sn++)
      {
          if( IS_SET( (1 << value), schematics_table[sn]->wear_flags ) 
          && !IS_SET( schematics_table[sn]->flags, SCHEMATIC_SECRET ) )
          {
             found++;
             ch_printf(ch, "&w&z[ID&w: %2d &zC&w: %3s &zN&w: %-20s&z] ", schematics_table[sn]->sn,
                       IS_SET( schematics_table[sn]->flags, SCHEMATIC_CRAFTABLE ) ? "Yes" : "No",
                       IS_SET( schematics_table[sn]->flags, SCHEMATIC_SECRET )    ? "Unknown"
                                                                                  : schematics_table[sn]->name );
             if( found % 2 == 0 )
                 ch_printf( ch, "\n\r" );

          }
     }
      if( found == 0 )
         ch_printf( ch, "\n\rNo matching entries found.\n\r" );
      else
         ch_printf( ch, "\n\r%d matching entries found.\n\r", found );
     return;
   }

   /* Search by layer */
   if( mode == 2 )
   {
      x = atoi(argument);
      if( x < 0 || x > 8 )  
      {
         ch_printf( ch, "There are only 8 possible layers.\n\r" ); 
         return;
      }
      if( x == 0 )
         value = x;
      else
         value = (1 << (x-1) );
      ch_printf( ch, "&w&zC&w = &zCraftable &w:&z N&w = &zName\n\r" );
      for( sn = 0; sn < top_schematic; sn++)
      {
        if( IS_SET( value, schematics_table[sn]->layer ) 
        && !IS_SET( schematics_table[sn]->flags, SCHEMATIC_SECRET ) )
        {
            found++;

            ch_printf(ch, "&w&z[ID&w: %2d &zC&w: %3s &zN&w: %-20s&z] ", schematics_table[sn]->sn,
                      IS_SET( schematics_table[sn]->flags, SCHEMATIC_CRAFTABLE ) ? "Yes" : "No",
                      IS_SET( schematics_table[sn]->flags, SCHEMATIC_SECRET )    ? "Unknown"
                                                                                 : schematics_table[sn]->name );
             if( found % 2 == 0 )
                 ch_printf( ch, "\n\r" );

        }
      }
      if( found == 0 )
         ch_printf( ch, "\n\rNo matching entries found.\n\r" );
      else
         ch_printf( ch, "\n\r%d matching entries found.\n\r", found );
      return;
   }
      
   /* Search by item type */
   if( mode == 3 )
   {
      value = get_otype(argument);
      if( value == -1 )
      {
         ch_printf( ch, "Invalid item type.\n\r" );
         return;
      }
      ch_printf( ch, "&w&zC&w = &zCraftable &w:&z N&w = &zName\n\r" );
      for( sn = 0; sn < top_schematic; sn++)
      {
          if( schematics_table[sn]->type == value  
          && !IS_SET( schematics_table[sn]->flags, SCHEMATIC_SECRET ) )
          {
             found++;
             ch_printf(ch, "&w&z[ID&w: %2d &zC&w: %3s &zN&w: %-20s&z] ", schematics_table[sn]->sn,
                       IS_SET( schematics_table[sn]->flags, SCHEMATIC_CRAFTABLE ) ? "Yes" : "No",
                       IS_SET( schematics_table[sn]->flags, SCHEMATIC_SECRET )    ? "Unknown"
                                                                                  : schematics_table[sn]->name );
             if( found % 2 == 0 )
                 ch_printf( ch, "\n\r" );

          }
      }
      if( found == 0 )
         ch_printf( ch, "\n\rNo matching entries found.\n\r" );
      else
         ch_printf( ch, "\n\r%d matching entries found.\n\r", found );
      return;
   } 
}

/*
 * This is an attempt to simplify the craft_menu command by allowing a predetermined 
 * workspace assemble the components. This is a little bit harder than the traditional 
 * way from a coding standpoint, because we are now separating items from a bag, and we 
 * may already have components input by the user.
 *
 * -Lajos
 */
void add_workspace_components( COMPONENT_LIST *component_list, CHAR_DATA *ch, COMPONENT_DATA *test_components[MAX_COMPONENT], sh_int top_component, OBJ_DATA *workspace )
{
   bool components_met[MAX_COMPONENT];
   int x, y;
   LIQUID_DATA *liquid;
   OBJ_DATA *obj, *next_content;
   OBJ_INDEX_DATA *component;

   if( workspace->item_type != ITEM_WORKSPACE ) /* A little redundancy never hurt anybody */
       return;

   /* Find out which components we already have */
   for( x = 0; x < top_component; x++ )
        components_met[x] = FALSE;

   for( x = 0; x < top_component; x++ )
   {
       for( y = 0; y < component_list->top_component; y++ )
       {
            if( test_components[x] == component_list->data[y] )
            {
                components_met[x] = TRUE;
                break;
            }
       }
   }

   /* By doing it by last content, we miss out on any items that are stacked.
    * But we do it as last content to make sure it was their most recent item handled.
    * As a protection measure, we should reloop the component list with the split object.
    * But then return to our point in the list, so no duplicates are counted.
    * Another new innovation is pre-extracting the object so any interruptions will not
    * destroy the engineered item, i.e. theft. This required the abort_creation function
    * to return components.
    * -Lajos
    */
    for ( obj = workspace->last_content; obj; obj = next_content )
    {
        next_content = obj->prev_content;
        for( x = 0; x < top_component; x++ )
        {
           if( components_met[x] == TRUE )
               continue;
           /* Skip secret items, unless they're already unlocked. */
           if( IS_SET( test_components[x]->flags, COMPONENT_SECRET ) && !IS_SET( component_list->component_enabled, (1 << x ) ) ) 
               continue;
           switch( test_components[x]->type )
           {
           default:
           case COMPONENT_OBJ_TYPE:
              if( obj->item_type == test_components[x]->sn )
                 components_met[x] = TRUE;
                 break;
           case COMPONENT_OBJ_VNUM:
              if( obj->pIndexData->vnum == test_components[x]->sn )
                 components_met[x] = TRUE;
                 break;
           }
           if( components_met[x] == FALSE && test_components[x]->asn != -1 ) /* Let's try for the alternative now */
           {
              switch( test_components[x]->atype )
              {
              case COMPONENT_OBJ_TYPE:
                 if( obj->item_type == test_components[x]->asn )
                    components_met[x] = TRUE;
                    break;
              case COMPONENT_OBJ_VNUM:
                if( obj->pIndexData->vnum == test_components[x]->sn )
                   components_met[x] = TRUE;
                   break;
              }
           }
           if( components_met[x] == TRUE )
           {
           /* Check for a false positive because of liquid components */
              if( IS_SET( test_components[x]->flags, COMPONENT_LIQUID ) )
              {
                 if( obj->item_type != ITEM_DRINK_CON ) /* Busted schematic */
                 {
                    bug( "add_workspace_components: liquid assigned to non-drinkcon, Type: %s ID: %d",
                          component_list->type == WEAPON_LIST ? "Weapon"
                                                              : "Schematic", component_list->sn );
                 }
                 components_met[x] = FALSE;
                 if( obj->value[1] <= 0 ) /* It is empty, what a damn shame */
                     continue;
                 if( IS_SET( test_components[x]->flags, COMPONENT_ALCOHOL ) )
                 {
                     liquid = get_liq_index( obj->value[2] );
                     if( liquid == NULL )
                         continue;
                     if( liquid->mod[COND_DRUNK] < 2 )
                         continue; /* 2 is a really weak beer */
                 }
                 else if( IS_SET( test_components[x]->flags, COMPONENT_NOT_ALCOHOL ) )
                 {
                     liquid = get_liq_index( obj->value[2] );
                     if( liquid == NULL )
                         continue;
                     if( liquid->mod[COND_DRUNK] > 0 ) /* No tolerance here. */
                         continue;
                 }
                 components_met[x] = TRUE;
              }
              component_list->data[component_list->top_component] = test_components[x];
              if( obj->count > 1 )
              {
                  separate_obj( obj );
                  obj_from_obj( obj );
                  component_list->components[component_list->top_component] = obj;
                  component_list->top_component++;
                  obj = workspace->last_content;
                  x = 0;
              }
              else
              {
                  obj_from_obj( obj );
                  component_list->components[component_list->top_component] = obj;
                  component_list->top_component++;
                  break;
              }
           }
        }
    }
}
