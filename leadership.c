/***************************************************************************

Star Wars Life 3.0a
Leadership Skills/Abilities

FOr credits see 'Help Credits' in game.

(c) 2001, 2002; FRPG Ltd.
All Rights Reserved

****************************************************************************/

#include <math.h> 
#include <sys/types.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "mud.h"

int ris_save( CHAR_DATA *ch, int chance, int ris );

void do_reinforcements( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    int chance, credits;
    
    if ( IS_NPC( ch ) || !ch->pcdata )
    	return;
    	
    strcpy( arg, argument );    

    
    switch( ch->substate )
    { 
    	default:
    	        if ( ch->backup_wait )
    	        {
    	            send_to_char( "&RYour reinforcements are already on the way.\n\r", ch );
    	            return;
    	        }
    	        
    	        if ( !ch->pcdata->clan )
    	        {
    	            send_to_char( "&RYou need to be a member of an organization before you can call for reinforcements.\n\r", ch );
    	            return;
    	        }    
                if( !clan_perform_action( ch, RANK_OFFICER ) )
                {
                    ch_printf( ch, "&RYour clan has not authorized you to solicit reinforcements.\n\r", ch );
                    return;
                }

                if( ch->mob_followers+3 > 3 )
                {
                    ch_printf( ch, "&RSave some men for other commanders, you cannot command that many.\n\r", ch );
                    return;
                }
    	        if ( ch->gold < ch->skill_level[LEADERSHIP_ABILITY] * 50 )
    	        {
    	            ch_printf( ch, "&RYou dont have enough credits to send for reinforcements.\n\r" );
    	            return;
    	        }    
    	        
    	        chance = (int) get_skill_percent(ch, gsn_reinforcements);
                if ( number_percent( ) < chance )
    		{
    		   send_to_char( "&GYou begin making the call for reinforcements.\n\r", ch);
    		   act( AT_PLAIN, "$n begins issuing orders into $s comlink.", ch,
		        NULL, argument , TO_ROOM );
		   add_timer ( ch , TIMER_DO_FUN , 1 , do_reinforcements , 1 );
    		   ch->dest_buf = str_dup(arg);
    		   return;
	        }
	        send_to_char("&RYou call for reinforcements but nobody answers.\n\r",ch);
	        learn_from_failure( ch, gsn_reinforcements );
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
    	        send_to_char("&RYou are interupted before you can finish your call.\n\r", ch);
    	        return;
    }
    
    ch->substate = SUB_NONE;
    
    send_to_char( "&GYour reinforcements are on the way.\n\r", ch);
    credits = ch->skill_level[LEADERSHIP_ABILITY] * 50;
    ch_printf( ch, "It cost you %d credits.\n\r", credits);
    ch->gold -= UMIN( credits , ch->gold );
             
    learn_from_success( ch, gsn_reinforcements );

    if( ch->pcdata->clan->trooper1 != 0 )
       ch->backup_mob = ch->pcdata->clan->trooper1;
    else
       ch->backup_mob = skill_table[gsn_reinforcements]->value;    

    ch->backup_wait = number_range(1,2);
    
}

void do_postguard( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    int chance, credits;
    
    if ( IS_NPC( ch ) || !ch->pcdata )
    	return;
    	
    strcpy( arg, argument );    
    
    switch( ch->substate )
    { 
    	default:
    	        if ( ch->backup_wait )
    	        {
    	            send_to_char( "&RYou already have backup coming.\n\r", ch );
    	            return;
    	        }
    	        
    	        if ( !ch->pcdata->clan )
    	        {
    	            send_to_char( "&RYou need to be a member of an organization before you can call for a guard.\n\r", ch );
    	            return;
    	        }    
                if( !clan_perform_action( ch, RANK_OFFICER ) )
                {
                    ch_printf( ch, "&RYour clan has not authorized you to solicit reinforcements.\n\r", ch );
                    return;
                }
    	        
    	        if ( ch->gold < ch->skill_level[LEADERSHIP_ABILITY] * 30 )
    	        {
    	            ch_printf( ch, "&RYou dont have enough credits.\n\r", ch );
    	            return;
    	        }    
    	        
    	        chance = (int) (get_skill_percent(ch, gsn_postguard));
                if ( number_percent( ) < chance )
    		{
    		   send_to_char( "&GYou begin making the call for reinforcements.\n\r", ch);
    		   act( AT_PLAIN, "$n begins issuing orders into $s comlink.", ch,
		        NULL, argument , TO_ROOM );
		   add_timer ( ch , TIMER_DO_FUN , 1 , do_postguard , 1 );
    		   ch->dest_buf = str_dup(arg);
    		   return;
	        }
	        send_to_char("&RYou call for a guard but nobody answers.\n\r",ch);
	        learn_from_failure( ch, gsn_postguard );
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
    	        send_to_char("&RYou are interupted before you can finish your call.\n\r", ch);
    	        return;
    }
    
    ch->substate = SUB_NONE;
    
    send_to_char( "&GYour guard is on the way.\n\r", ch);
    
    credits = ch->skill_level[LEADERSHIP_ABILITY] * 20;
    ch_printf( ch, "It cost you %d credits.\n\r", credits);
    ch->gold -= UMIN( credits , ch->gold );

    learn_from_success( ch, gsn_postguard );
    
    if( ch->pcdata->clan->guard1 != 0 )
       ch->backup_mob = ch->pcdata->clan->guard1;
    else
       ch->backup_mob = skill_table[gsn_postguard]->value;

    ch->backup_wait = 1;

}

void do_add_patrol ( CHAR_DATA *ch , char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    int chance, credits;
    
    if ( IS_NPC( ch ) || !ch->pcdata )
    	return;
    	
    strcpy( arg, argument );    
    
    switch( ch->substate )
    { 
    	default:
    	        if ( ch->backup_wait )
    	        {
    	            send_to_char( "&RYou already have backup patrol coming.\n\r", ch );
    	            return;
    	        }
    	        
    	        if ( !ch->pcdata->clan )
    	        {
    	            send_to_char( "&RYou need to be a member of an organization before you can call for a patrol.\n\r", ch );
    	            return;
    	        }    
                if( !clan_perform_action( ch, RANK_OFFICER ) )
                {
                    ch_printf( ch, "&RYour clan has not authorized you to solicit reinforcements.\n\r", ch );
                    return;
                }

    	        if ( ch->gold < ch->skill_level[LEADERSHIP_ABILITY] * 30 )
    	        {
    	            ch_printf( ch, "&RYou dont have enough credits.\n\r", ch );
    	            return;
    	        }    
    	        
    	        chance = (int) (get_skill_percent(ch, gsn_addpatrol));
                if ( number_percent( ) < chance )
    		{
    		   send_to_char( "&GYou begin making the call for a patrol.\n\r", ch);
    		   act( AT_PLAIN, "$n begins issuing orders into $s comlink.", ch,
		        NULL, argument , TO_ROOM );
		   add_timer ( ch , TIMER_DO_FUN , 1 , do_add_patrol , 1 );
    		   ch->dest_buf = str_dup(arg);
    		   return;
	        }
	        send_to_char("&RYou call for a patrol but nobody answers.\n\r",ch);
	        learn_from_failure( ch, gsn_addpatrol );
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
    	        send_to_char("&RYou are interupted before you can finish your call.\n\r", ch);
    	        return;
    }
    
    ch->substate = SUB_NONE;
    
    send_to_char( "&GYour patrol is on the way.\n\r", ch);
    
    credits = ch->skill_level[LEADERSHIP_ABILITY] * 20;
    ch_printf( ch, "It cost you %d credits.\n\r", credits);
    ch->gold -= UMIN( credits , ch->gold );

    learn_from_success( ch, gsn_addpatrol );
    
    if( ch->pcdata->clan->patrol1 != 0 )
       ch->backup_mob = ch->pcdata->clan->patrol1;
    else
       ch->backup_mob = skill_table[gsn_addpatrol]->value;

    ch->backup_wait = 1;
}

void do_elite_patrol ( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    int chance, credits;
    
    if ( IS_NPC( ch ) || !ch->pcdata )
    	return;
    	
    strcpy( arg, argument );    
    
    switch( ch->substate )
    { 
    	default:
    	        if ( ch->backup_wait )
    	        {
    	            send_to_char( "&RYou already have an elite patrol coming.\n\r", ch );
    	            return;
    	        }
    	        
    	        if ( !ch->pcdata->clan )
    	        {
    	            send_to_char( "&RYou need to be a member of an organization before you can call for an elite patrol.\n\r", ch );
    	            return;
    	        }    
    	        
                if( !clan_perform_action( ch, RANK_OFFICER ) )
                {
                    ch_printf( ch, "&RYour clan has not authorized you to solicit reinforcements.\n\r", ch );
                    return;
                }

    	        if ( ch->gold < ch->skill_level[LEADERSHIP_ABILITY] * 50 )
    	        {
    	            ch_printf( ch, "&RYou dont have enough credits.\n\r", ch );
    	            return;
    	        }    
    	        
    	        chance = (int) (get_skill_percent(ch, gsn_elitepatrol));
                if ( number_percent( ) < chance )
    		{
    		   send_to_char( "&GYou begin making the call for an elite patrol.\n\r", ch);
    		   act( AT_PLAIN, "$n begins issuing orders into $s comlink.", ch,
		        NULL, argument , TO_ROOM );
		   add_timer ( ch , TIMER_DO_FUN , 1 , do_elite_patrol , 1 );
    		   ch->dest_buf = str_dup(arg);
    		   return;
	        }
	        send_to_char("&RYou call for an elite patrol but nobody answers.\n\r",ch);
	        learn_from_failure( ch, gsn_elitepatrol );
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
    	        send_to_char("&RYou are interupted before you can finish your call.\n\r", ch);
    	        return;
    }
    
    ch->substate = SUB_NONE;
    
    send_to_char( "&GYour elite patrol is on the way.\n\r", ch);
    
    credits = ch->skill_level[LEADERSHIP_ABILITY] * 50;
    ch_printf( ch, "It cost you %d credits.\n\r", credits);
    ch->gold -= UMIN( credits , ch->gold );

    learn_from_success( ch, gsn_elitepatrol );
    
    if( ch->pcdata->clan->patrol2 != 0 )
       ch->backup_mob = ch->pcdata->clan->patrol2;
    else
       ch->backup_mob = skill_table[gsn_elitepatrol]->value;

    ch->backup_wait = 1;

}

void do_special_forces ( CHAR_DATA *ch , char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    int chance, credits;
    
    if ( IS_NPC( ch ) || !ch->pcdata )
    	return;
    	
    strcpy( arg, argument );    

    
    switch( ch->substate )
    { 
    	default:
    	        if ( ch->backup_wait )
    	        {
    	            send_to_char( "&RYour Special Forces are already on the way.\n\r", ch );
    	            return;
    	        }
    	        
    	        if ( !ch->pcdata->clan )
    	        {
    	            send_to_char( "&RYou need to be a member of an organization before you can call for Special Forces.\n\r", ch );
    	            return;
    	        }    
    	        
                if( !clan_perform_action( ch, RANK_OFFICER ) )
                {
                    ch_printf( ch, "&RYour clan has not authorized you to solicit reinforcements.\n\r", ch );
                    return;
                }

                if( ch->mob_followers+3 > 3 )
                {
                    ch_printf( ch, "&RSave some men for other commanders, you cannot command that many.\n\r", ch );
                    return;
                }

    	        if ( ch->gold < ch->skill_level[LEADERSHIP_ABILITY] * 60 )
    	        {
    	            ch_printf( ch, "&RYou dont have enough credits to send for Special forces.\n\r" );
    	            return;
    	        }    
    	        
    	        chance = (int) (get_skill_percent(ch, gsn_specialforces));
                if ( number_percent( ) < chance )
    		{
    		   send_to_char( "&GYou begin making the call for Special Forces.\n\r", ch);
    		   act( AT_PLAIN, "$n begins issuing orders into $s comlink.", ch,
		        NULL, argument , TO_ROOM );
		   add_timer ( ch , TIMER_DO_FUN , 1 , do_special_forces , 1 );
    		   ch->dest_buf = str_dup(arg);
    		   return;
	        }
	        send_to_char("&RYou call for Special Forces but nobody answers.\n\r",ch);
	        learn_from_failure( ch, gsn_specialforces );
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
    	        send_to_char("&RYou are interupted before you can finish your call.\n\r", ch);
    	        return;
    }
    
    ch->substate = SUB_NONE;
    
    send_to_char( "&GYour reinforcements are on the way.\n\r", ch);
    credits = ch->skill_level[LEADERSHIP_ABILITY] * 60;
    ch_printf( ch, "It cost you %d credits.\n\r", credits);
    ch->gold -= UMIN( credits , ch->gold );
             
    learn_from_success( ch, gsn_specialforces );
    
    if( ch->pcdata->clan->trooper2 != 0 )
       ch->backup_mob = ch->pcdata->clan->trooper2;
    else
       ch->backup_mob = skill_table[gsn_specialforces]->value;

    ch->backup_wait = number_range(1,2);
    
}

void do_elite_guard ( CHAR_DATA *ch , char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    int chance, credits;
    
    if ( IS_NPC( ch ) || !ch->pcdata )
    	return;
    	
    strcpy( arg, argument );    
    
    switch( ch->substate )
    { 
    	default:
    	        if ( ch->backup_wait )
    	        {
    	            send_to_char( "&RYou already have elite backup coming.\n\r", ch );
    	            return;
    	        }
    	        
    	        if ( !ch->pcdata->clan )
    	        {
    	            send_to_char( "&RYou need to be a member of an organization before you can call for an elite guard.\n\r", ch );
    	            return;
    	        }    
    	        
                if( !clan_perform_action( ch, RANK_OFFICER ) )
                {
                    ch_printf( ch, "&RYour clan has not authorized you to solicit reinforcements.\n\r", ch );
                    return;
                }

    	        if ( ch->gold < ch->skill_level[LEADERSHIP_ABILITY] * 50 )
    	        {
    	            ch_printf( ch, "&RYou dont have enough credits.\n\r", ch );
    	            return;
    	        }    
    	        
    	        chance = (int) (get_skill_percent(ch, gsn_eliteguard));
                if ( number_percent( ) < chance )
    		{
    		   send_to_char( "&GYou begin making the call for elite reinforcements.\n\r", ch);
    		   act( AT_PLAIN, "$n begins issuing orders into $s comlink.", ch,
		        NULL, argument , TO_ROOM );
		   add_timer ( ch , TIMER_DO_FUN , 1 , do_elite_guard , 1 );
    		   ch->dest_buf = str_dup(arg);
    		   return;
	        }
	        send_to_char("&RYou call for an elite guard but nobody answers.\n\r",ch);
	        learn_from_failure( ch, gsn_eliteguard );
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
    	        send_to_char("&RYou are interupted before you can finish your call.\n\r", ch);
    	        return;
    }
    
    ch->substate = SUB_NONE;
    
    send_to_char( "&GYour elite guard is on the way.\n\r", ch);
    
    credits = ch->skill_level[LEADERSHIP_ABILITY] * 50;
    ch_printf( ch, "It cost you %d credits.\n\r", credits);
    ch->gold -= UMIN( credits , ch->gold );

    learn_from_success( ch, gsn_eliteguard );

    if( ch->pcdata->clan->guard2 != 0 )
       ch->backup_mob = ch->pcdata->clan->guard2;
    else
       ch->backup_mob = skill_table[gsn_eliteguard]->value;

    ch->backup_wait = 1;

}

/*
 * Types of summoned mobs       : Quality of summoned mobs
 * 1 - Reinforcements           : 1 - Standard
 * 2 - Guards                   : 2 - Elite
 * 3 - Patrols 
 * -Lajos
 */
void add_reinforcements( CHAR_DATA *ch )
{
     MOB_INDEX_DATA  * pMobIndex;
     OBJ_DATA        * blaster;
     OBJ_INDEX_DATA  * pObjIndex;
     CLAN_DATA       * clan;
     int               type;    /* Type of summoned mob */     
     int               quality; /* Quality of summoned mob */
     CHAR_DATA        *mob[3];   /* Max count */
     int               count, mob_cnt;
     char buf[MAX_STRING_LENGTH];

     if ( ( pMobIndex = get_mob_index( ch->backup_mob ) ) == NULL )
        return;         

     if( !ch->pcdata->clan )
        return;

     clan = ch->pcdata->clan;
     /* You try to make something look cleaner, but then a switch doesn't work because
      * the values aren't constant. BLEAH.
      * -Lajos
      */
     if( ch->backup_mob == clan->trooper1 || ch->backup_mob == skill_table[gsn_reinforcements]->value )
     {
        type    = 1; 
        quality = 1;
        count   = 3;
     }
     else 
     if( ch->backup_mob == clan->trooper2 || ch->backup_mob == skill_table[gsn_specialforces]->value )
     { 
        type    = 1; 
        quality = 2;
        count   = 3;
     }
     else
     if( ch->backup_mob == clan->guard1   || ch->backup_mob == skill_table[gsn_postguard]->value ) 
     {
        type    = 2; 
        quality = 1;
        count   = 1;
     }
     else
     if( ch->backup_mob == clan->guard2   || ch->backup_mob == skill_table[gsn_eliteguard]->value )
     {
        type    = 2; 
        quality = 2;
        count   = 1;
     }
     else
     if( ch->backup_mob == clan->patrol1  || ch->backup_mob == skill_table[gsn_addpatrol]->value )
     {
          type    = 3; 
          quality = 1; 
          count   = 1;
     }
     else
     if( ch->backup_mob == clan->patrol2  || ch->backup_mob == skill_table[gsn_elitepatrol]->value )
     { 
         type    = 3;
         quality = 2;
         count   = 1;
     }
     else
     {
         type    = 1;
         quality = 1; 
         count   = 3;
     }

     if( quality == 1 ) /* Standard Fare */
     {
        if( type == 1 )
           ch_printf( ch, "Your reinforcements have arrived.\n\r" );
        else if( type == 2 )
           ch_printf( ch, "Your guard has arrived.\n\r" );
        else
           ch_printf( ch, "Your patrol has arrived.\n\r" );        
        for( mob_cnt = 0; mob_cnt < count; mob_cnt++ )
        {
            int ability;
            mob[mob_cnt] = create_mobile( pMobIndex );
            char_to_room( mob[mob_cnt], ch->in_room );
            act( AT_IMMORT, "$N has arrived.", ch, NULL, mob[mob_cnt], TO_ROOM );
            mob[mob_cnt]->top_level  = ch->skill_level[LEADERSHIP_ABILITY];
            for ( ability = 0 ; ability < MAX_ABILITY ; ability++ )
                     mob[mob_cnt]->skill_level[ability] = mob[mob_cnt]->top_level;
            mob[mob_cnt]->hit        = mob[mob_cnt]->top_level*25;
            mob[mob_cnt]->max_hit    = mob[mob_cnt]->hit;
            mob[mob_cnt]->armor      = 100- mob[mob_cnt]->top_level*3;
            mob[mob_cnt]->damroll    = mob[mob_cnt]->top_level/4;
            mob[mob_cnt]->hitroll    = mob[mob_cnt]->top_level/4;
            mob[mob_cnt]->perm_str   = ch->skill_level[LEADERSHIP_ABILITY]/5;
            mob[mob_cnt]->perm_int   = ch->skill_level[LEADERSHIP_ABILITY]/5;
            mob[mob_cnt]->perm_wis   = ch->skill_level[LEADERSHIP_ABILITY]/5;
            mob[mob_cnt]->perm_dex   = ch->skill_level[LEADERSHIP_ABILITY]/5;
            mob[mob_cnt]->perm_con   = ch->skill_level[LEADERSHIP_ABILITY]/5;
            mob[mob_cnt]->perm_cha   = ch->skill_level[LEADERSHIP_ABILITY]/5;
            mob[mob_cnt]->perm_lck   = ch->skill_level[LEADERSHIP_ABILITY]/5;

            mob[mob_cnt]->numattacks = 2;
            if (ch->subclass == SUBCLASS_OFFICER)
            {
                if (mob[mob_cnt]->hit <= 16000)
                {
                    mob[mob_cnt]->hit     *= 2;
                    mob[mob_cnt]->max_hit *= 2;
                }
                else
                {
                    mob[mob_cnt]->hit     = 32000;
                    mob[mob_cnt]->max_hit = 32000;
                }
                if (mob[mob_cnt]->hit <= 16000)
                {
                    mob[mob_cnt]->hit     *= 2;
                    mob[mob_cnt]->max_hit *= 2;
                }
                mob[mob_cnt]->armor       *= 2;
                mob[mob_cnt]->damroll     *= 2;
                mob[mob_cnt]->hitroll     *= 2;
                mob[mob_cnt]->numattacks  *= 2;
                mob[mob_cnt]->perm_str    *= 2;
                mob[mob_cnt]->perm_int    *= 2;
                mob[mob_cnt]->perm_wis    *= 2;
                mob[mob_cnt]->perm_dex    *= 2;
                mob[mob_cnt]->perm_con    *= 2;
                mob[mob_cnt]->perm_cha    *= 2;
                mob[mob_cnt]->perm_lck    *= 2;
            }
            if ( mob[mob_cnt]->mob_clan )
               STRFREE ( mob[mob_cnt]->mob_clan );
            if ( ch->pcdata && ch->pcdata->clan )
               mob[mob_cnt]->mob_clan = STRALLOC( ch->pcdata->clan->name );
            sprintf( buf, "(%s) %s", clan->name, mob[mob_cnt]->short_descr );
            STRFREE( mob[mob_cnt]->short_descr );
            STRFREE( mob[mob_cnt]->name );
            mob[mob_cnt]->short_descr = STRALLOC( buf );
            mob[mob_cnt]->name        = STRALLOC( buf );
            sprintf( buf, "(%s) %s", clan->name, mob[mob_cnt]->long_descr  );
            STRFREE( mob[mob_cnt]->long_descr );
            mob[mob_cnt]->long_descr = STRALLOC( buf );
            if ( mob[mob_cnt]->master )
               stop_follower( mob[mob_cnt] );
            if( type == 1 )
            {
               SET_BIT( mob[mob_cnt]->affected_by, AFF_CHARM );
               add_follower( mob[mob_cnt], ch );
            }
            else if( type == 2 )
            {
                if( !IS_SET( mob[mob_cnt]->act, ACT_SENTINEL ) )
                    SET_BIT( mob[mob_cnt]->act, ACT_SENTINEL );
            }
            else
            {
                if( IS_SET( mob[mob_cnt]->act, ACT_SENTINEL ) )
                    REMOVE_BIT( mob[mob_cnt]->act, ACT_SENTINEL );
            }

            if ( ( pObjIndex = get_obj_index( OBJ_VNUM_BLASTECH_E11 ) ) != NULL )
            {
               blaster = create_object( pObjIndex, mob[mob_cnt]->top_level );
               obj_to_char( blaster, mob[mob_cnt] );
               equip_char( mob[mob_cnt], blaster, WEAR_WIELD );                        
               do_setblaster( mob[mob_cnt] , "full" );
            } 
        }
        return;
     }
     else if( quality == 2 ) /* Special forces */
     {
        if( type == 1 )
           ch_printf( ch, "Your special forces have arrived.\n\r" );
        else if( type == 2 )
           ch_printf( ch, "Your elite guard has arrived.\n\r" );
        else
           ch_printf( ch, "Your elite patrol has arrived.\n\r" );

        for ( mob_cnt = 0 ; mob_cnt < count ; mob_cnt++ )
        {
            int ability;
            mob[mob_cnt] = create_mobile( pMobIndex );
            char_to_room( mob[mob_cnt], ch->in_room );
            act( AT_IMMORT, "$N has arrived.", ch, NULL, mob[mob_cnt], TO_ROOM );
            mob[mob_cnt]->top_level  = ch->skill_level[LEADERSHIP_ABILITY];
            for ( ability = 0 ; ability < MAX_ABILITY ; ability++ )
                     mob[mob_cnt]->skill_level[ability] = mob[mob_cnt]->top_level;
            mob[mob_cnt]->hit        = mob[mob_cnt]->top_level*35;
            mob[mob_cnt]->max_hit    = mob[mob_cnt]->hit;
            mob[mob_cnt]->armor      = 100- mob[mob_cnt]->top_level*5;
            mob[mob_cnt]->damroll    = mob[mob_cnt]->top_level/2;
            mob[mob_cnt]->hitroll    = mob[mob_cnt]->top_level/2;
            mob[mob_cnt]->numattacks = 3;
            mob[mob_cnt]->perm_str   = ch->skill_level[LEADERSHIP_ABILITY]/4;
            mob[mob_cnt]->perm_int   = ch->skill_level[LEADERSHIP_ABILITY]/4;
            mob[mob_cnt]->perm_wis   = ch->skill_level[LEADERSHIP_ABILITY]/4;
            mob[mob_cnt]->perm_dex   = ch->skill_level[LEADERSHIP_ABILITY]/4;
            mob[mob_cnt]->perm_con   = ch->skill_level[LEADERSHIP_ABILITY]/4;
            mob[mob_cnt]->perm_cha   = ch->skill_level[LEADERSHIP_ABILITY]/4;
            mob[mob_cnt]->perm_lck   = ch->skill_level[LEADERSHIP_ABILITY]/4;

            if (ch->subclass == SUBCLASS_OFFICER)
            {
                if (mob[mob_cnt]->hit <= 16000)
                {
                    mob[mob_cnt]->hit     *= 2;
                    mob[mob_cnt]->max_hit *= 2;
                }
                else
                {
                    mob[mob_cnt]->hit     = 32000;
                    mob[mob_cnt]->max_hit = 32000;
                }
                if (mob[mob_cnt]->hit <= 16000)
                {
                    mob[mob_cnt]->hit     *= 2;
                    mob[mob_cnt]->max_hit *= 2;
                }
                mob[mob_cnt]->armor       *= 2;
                mob[mob_cnt]->damroll     *= 2;
                mob[mob_cnt]->hitroll     *= 2;
                mob[mob_cnt]->numattacks  *= 2;
                mob[mob_cnt]->perm_str    *= 2;
                mob[mob_cnt]->perm_int    *= 2;
                mob[mob_cnt]->perm_wis    *= 2;
                mob[mob_cnt]->perm_dex    *= 2;
                mob[mob_cnt]->perm_con    *= 2;
                mob[mob_cnt]->perm_cha    *= 2;
                mob[mob_cnt]->perm_lck    *= 2;
            }
            if ( mob[mob_cnt]->mob_clan )
               STRFREE ( mob[mob_cnt]->mob_clan );
            if ( ch->pcdata && ch->pcdata->clan )
               mob[mob_cnt]->mob_clan = STRALLOC( ch->pcdata->clan->name );
            sprintf( buf, "(%s) %s", clan->name, mob[mob_cnt]->short_descr );
            STRFREE( mob[mob_cnt]->short_descr );
            STRFREE( mob[mob_cnt]->name );
            mob[mob_cnt]->short_descr = STRALLOC( buf );
            mob[mob_cnt]->name        = STRALLOC( buf );
            sprintf( buf, "(%s) %s", clan->name, mob[mob_cnt]->long_descr  );
            STRFREE( mob[mob_cnt]->long_descr );
            mob[mob_cnt]->long_descr = STRALLOC( buf );
            if ( mob[mob_cnt]->master )
               stop_follower( mob[mob_cnt] );
            if( type == 1 )      /* Reinforcements */
            {
               SET_BIT( mob[mob_cnt]->affected_by, AFF_CHARM );
               add_follower( mob[mob_cnt], ch );
            }
            else if( type == 2 ) /* Guards */
            {
                if( !IS_SET( mob[mob_cnt]->act, ACT_SENTINEL ) )
                    SET_BIT( mob[mob_cnt]->act, ACT_SENTINEL );
            }
            else                /* Patrols */
            {
                if( IS_SET( mob[mob_cnt]->act, ACT_SENTINEL ) )
                    REMOVE_BIT( mob[mob_cnt]->act, ACT_SENTINEL );
            }
            if ( ( pObjIndex = get_obj_index( OBJ_VNUM_BLASTECH_E11 ) ) != NULL )
            {
                 blaster = create_object( pObjIndex, mob[mob_cnt]->top_level );
                 obj_to_char( blaster, mob[mob_cnt] );
                 equip_char( mob[mob_cnt], blaster, WEAR_WIELD );                       
                 do_setblaster( mob[mob_cnt] , "full" );
            } 
        }
        return;
     }
}

void do_torture( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;
    int chance, dam;
    bool fail;
    
    if ( !IS_NPC(ch)
    &&  !knows_skill(ch, gsn_torture) )
    {
	send_to_char(
	    "Your mind races as you realize you have no idea how to do that.\n\r", ch );
	return;
    }

    one_argument( argument, arg );

    if ( ch->mount )
    {
	send_to_char( "You can't get close enough while mounted.\n\r", ch );
	return;
    }

    if ( arg[0] == '\0' )
    {
	send_to_char( "Torture whom?\n\r", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "They aren't here.\n\r", ch );
	return;
    }

    if ( victim == ch )
    {
	send_to_char( "Are you masacistic or what...\n\r", ch );
	return;
    }
    
    if( IS_NPC(victim) )
    {
       if ( IS_AWAKE(victim) )
       {
   	   send_to_char( "Try stunning or sleeping them first!!!\n\r", ch );
	   return;
       }
    }
    else
    {
       if (!IS_SET(victim->pcdata->flags, PCFLAG_BOUND) && IS_AWAKE( victim) )    
       {
          send_to_char( "Try subduing them first.\n\r", ch );
          return;
       }
    }
    if ( is_safe( ch, victim ) )
      return;

    if ( victim->fighting )
    {
	send_to_char( "You can't torture someone whos in combat.\n\r", ch );
	return;
    }
        
    WAIT_STATE( ch, skill_table[gsn_torture]->beats );
    
    fail = FALSE;
    chance = ris_save( victim, ch->skill_level[LEADERSHIP_ABILITY], RIS_PARALYSIS );
    if ( chance == 1000 )
      fail = TRUE;
    else
      fail = saves_para_petri( chance, victim );

   if ( !IS_NPC(ch) && !IS_NPC(victim) )
      chance = sysdata.stun_plr_vs_plr;
    else
      chance = sysdata.stun_regular;
    if ( !fail
    && (  IS_NPC(ch)
    || (number_percent( ) + chance) < get_skill_percent(ch, gsn_torture) ) )
    {
	learn_from_success( ch, gsn_torture );
	WAIT_STATE( ch,     2 * PULSE_VIOLENCE );
	WAIT_STATE( victim, PULSE_VIOLENCE );
	act( AT_SKILL, "$N slowly tortures you. The pain is excruciating.", victim, NULL, ch, TO_CHAR );
	act( AT_SKILL, "You torture $N, leaving $M screaming in pain.", ch, NULL, victim, TO_CHAR );
	act( AT_SKILL, "$n tortures $N, leaving $M screaming in agony!", ch, NULL, victim, TO_NOTVICT );
        
        dam = dice( ch->skill_level[LEADERSHIP_ABILITY]/10 , 4 );
        dam = URANGE( 0, victim->max_hit-10, dam ); 
        victim->hit -= dam;
        victim->max_hit -= dam;
        
        ch_printf( victim, "You lose %d permanent hit points." ,dam);
        ch_printf( ch, "They lose %d permanent hit points." , dam);
         
    }
    else
    {
	act( AT_SKILL, "$N tries to cut off your finger!", victim, NULL, ch, TO_CHAR );
	act( AT_SKILL, "You mess up big time.", ch, NULL, victim, TO_CHAR );
	act( AT_SKILL, "$n tries to painfully torture $N.", ch, NULL, victim, TO_NOTVICT );
	WAIT_STATE( ch,     2 * PULSE_VIOLENCE );
        learn_from_failure( ch, gsn_torture );
        if(!IS_NPC(ch))
        {
           if(IS_SET(ch->pcdata->flags, PCFLAG_BOUND))
              return;
        }
        global_retcode = multi_hit( victim, ch, TYPE_UNDEFINED );   
    }
    return;
    
}

void do_jail ( CHAR_DATA *ch , char *argument )
{
    CHAR_DATA *victim =NULL;
    CLAN_DATA   *clan =NULL;
    ROOM_INDEX_DATA *jail =NULL;
    
    if ( IS_NPC (ch) ) return;
    
    if ( !ch->pcdata || ( clan = ch->pcdata->clan ) == NULL )
    {
	send_to_char( "Only members of organizations can jail their enemies.\n\r", ch );
	return;
    }

    jail = get_room_index( clan->jail );
    if ( !jail && clan->mainclan )
       jail = get_room_index( clan->mainclan->jail );
    
    if ( !jail )
    {
	send_to_char( "Your orginization does not have a suitable prison.\n\r", ch );
	return;
    }

/***********
** Commented out, to make it so ppl can jail from anywhere
************
    if ( jail->area && ch->in_room->area 
    && jail->area != ch->in_room->area &&
    ( !jail->area->planet || jail->area->planet != ch->in_room->area->planet ) )
    {
         send_to_char( "Your orginizations prison is to far away.\n\r", ch );
	 return;
    }
************
** End COmmenting
***********/
        
    if ( ch->mount )
    {
	send_to_char( "You can't do that while mounted.\n\r", ch );
	return;
    }

    if ( argument[0] == '\0' )
    {
	send_to_char( "Jail who?\n\r", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, argument ) ) == NULL )
    {
	send_to_char( "They aren't here.\n\r", ch );
	return;
    }

    if ( victim == ch )
    {
	send_to_char( "That's pointless.\n\r", ch );
	return;
    }

    if ( IS_NPC(victim) )
    {
	send_to_char( "That would be a waste of time.\n\r", ch );
	return;
    }

    if ( IS_SET( ch->in_room->room_flags, ROOM_SAFE ) )
    {
	set_char_color( AT_MAGIC, ch );
	send_to_char( "This isn't a good place to do that.\n\r", ch );
	return;
    }

    if ( ch->position == POS_FIGHTING )
    {
        send_to_char( "Interesting combat technique.\n\r" , ch );
        return;
    }
    
    if ( ch->position <= POS_SLEEPING )
    {
        send_to_char( "In your dreams or what?\n\r" , ch );
        return;
    }
    if(!IS_SET(victim->pcdata->flags, PCFLAG_BOUND))
    {
       if ( victim->position >= POS_SLEEPING )
       {
           send_to_char( "You will have to stun or bind them first.\n\r" , ch );
           return;
       }
    }
	send_to_char( "You have them escorted off to jail.\n\r", ch );
	act( AT_ACTION, "You wake up in a jail cell.\n\r", ch, NULL, victim, TO_VICT    );
	act( AT_ACTION, "$n has $N escorted away.\n\r",  ch, NULL, victim, TO_NOTVICT );

    char_from_room ( victim );
    char_to_room ( victim , jail );

    act( AT_ACTION, "The door opens briefly as $n is shoved into the room.\n\r",  victim, NULL, NULL, TO_ROOM );
    learn_from_success( ch , gsn_jail );
    return;        
}

void do_battlecry( CHAR_DATA *ch, char *argument )
{
  int level, chance;
  SKILLTYPE *skill = get_skilltype( gsn_battlecry );
  CHAR_DATA *victim;


  if ( !ch->fighting )
  {
    send_to_char( "But you aren't fighting!\n\r", ch );
    return;
  }
  level  = IS_NPC(ch) ? ch->top_level
                      : ch->skill_level[LEADERSHIP_ABILITY];

  chance = IS_NPC(ch) ? 100
                      : get_skill_percent(ch, gsn_battlecry);

  if( number_percent() < chance )
  {
     if ( skill->hit_char && skill->hit_char[0] != '\0' )
        act( AT_ACTION, skill->hit_char, ch, NULL, NULL, TO_CHAR );
     if ( skill->hit_room && skill->hit_room[0] != '\0' )
        act( AT_ACTION, skill->hit_room, ch, NULL, NULL, TO_ROOM );
     for( victim = ch->in_room->first_person; victim; victim = victim->next_in_room )
     {
        if( is_same_group( ch, victim ) )
        {
           if( skill->hit_vict && skill->hit_vict[0] != '\0' && ch != victim )
               act( AT_ACTION, skill->hit_vict, ch, NULL, victim, TO_VICT );
           if( skill->affects )
               spell_affectchar( gsn_battlecry, level, ch, victim );
        }
     }
     learn_from_success( ch, gsn_battlecry );
  }
  else
  {
     if( skill->miss_char && skill->miss_char[0] != '\0' )
        act( AT_ACTION, skill->miss_char, ch, NULL, NULL, TO_CHAR );
     if( skill->miss_room && skill->miss_room[0] != '\0' )
        act( AT_ACTION, skill->miss_room, ch, NULL, NULL, TO_ROOM );
     for( victim = ch->in_room->first_person; victim; victim = victim->next_in_room )
     {
        if( is_same_group( ch, victim ) && ch != victim )
        {
           if( skill->miss_vict && skill->miss_vict[0] != '\0' && ch != victim )
               act( AT_ACTION, skill->miss_vict, ch, NULL, victim, TO_VICT );
        }
     }
     learn_from_failure( ch, gsn_battlecry );
  }
  WAIT_STATE(ch, PULSE_VIOLENCE );
}

void do_dismiss( CHAR_DATA *ch, char *argument )
{
   CLAN_DATA *clan;
   CHAR_DATA *victim;
   int rank;
   bool has_authority = FALSE;

   if( IS_NPC(ch) )
      return;
   if( !ch->pcdata->clan )
   {
      send_to_char( "Dismiss whom on what authority?\n\r", ch );
      return;
   }
   clan = ch->pcdata->clan;
   rank = rank_slot_to_sn( clan, ch->pcdata->clanlevel );

   if( !IS_SET( clan->ranks[rank]->flags, RANK_OFFICER ) && !IS_SET( clan->ranks[rank]->flags, RANK_LEADER ) )
   {
      send_to_char( "Your clan hasn't seen fit to give you that authority.\n\r", ch );
      return;
   }

   victim = get_char_room( ch, argument );

   if( !victim )
   {
      send_to_char( "Dismiss whom?\n\r", ch );
      return;
   }
 
   if( !IS_NPC( victim ) )
   {
      send_to_char( "Very funny.\n\r", ch );
      return;
   }
 
   if( victim->mob_clan && str_cmp( victim->mob_clan, clan->name ) )
   {
      send_to_char( "You can only dismiss people from your clan.\n\r", ch );
      return;
   }

   if( victim->master && victim->master != ch )
   {
      if( !IS_NPC( victim->master) )
      {  
         /* Most of these are probably rare, like dominated ex-charmies, or maybe an outcast */
         if( !victim->master->pcdata->clan )
            has_authority = FALSE;
         else
         if( victim->master->pcdata->clan != ch->pcdata->clan )
            has_authority = FALSE;
         else
         if( ch_has_authority( ch, victim->master ) )
            has_authority = TRUE;
         else
            has_authority = FALSE;
         if( !has_authority )
         {
            send_to_char( "You have no authority to do that.\n\r", ch );
            return;
         }
      }
   }
   /* Absolutely no reason from this point on, not to unsummon the mob. */
   act( AT_MAGIC, "You dismiss $N.", ch, clan->name, victim, TO_CHAR );
   act( AT_MAGIC, "$n dismisses $N.", ch, clan->name, victim, TO_NOTVICT );
   act( AT_MAGIC, "$n dismisses you.", ch, clan->name, victim, TO_VICT );
   if( victim->master )
      stop_follower( victim );
   extract_char( victim, TRUE );
}

