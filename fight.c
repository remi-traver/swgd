//soul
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
*			    Battle & death module			   *
****************************************************************************/

#include <sys/types.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/dir.h>
#include "mud.h"

extern char		lastplayercmd[MAX_INPUT_LENGTH];
extern CHAR_DATA *	gch_prev;

/* From Honour.c */
extern void gain_honour (CHAR_DATA *ch, int hincrease);
extern void loose_honour (CHAR_DATA *ch, int hdecrease);

/* From Skills.c */
extern int ris_save( CHAR_DATA *ch, int chance, int ris );
extern bool check_evade (CHAR_DATA *ch, CHAR_DATA *victim);

/*
 * Local functions.
 */
void	dam_message	args( ( CHAR_DATA *ch, CHAR_DATA *victim, int dam,
			    int dt, int attacknum ) );
void	death_cry	args( ( CHAR_DATA *ch ) );
void	group_gain	args( ( CHAR_DATA *ch, CHAR_DATA *victim ) );
int	xp_compute	args( ( CHAR_DATA *gch, CHAR_DATA *victim ) );
int	align_compute	args( ( CHAR_DATA *gch, CHAR_DATA *victim ) );
ch_ret	one_hit		args( ( CHAR_DATA *ch, CHAR_DATA *victim, int dt ) );
int	obj_hitroll	args( ( OBJ_DATA *obj ) );
int     get_attack      args( ( CHAR_DATA *ch, int sn ) );

bool    get_cover( CHAR_DATA *ch );
bool	dual_flip = FALSE;

//below from skills.c
void	learn_style( CHAR_DATA *ch);

//below from unarmed.c
ch_ret combo_hit(CHAR_DATA *ch, CHAR_DATA *victim);

bool check_hit (CHAR_DATA *ch, CHAR_DATA *victim, int prof_bonus)
{
    int victim_ac;
    int diceroll;
    int thac0;
    int thac0_00;
    int thac0_32;
  


    //calculate thac0
    thac0_00 = 20;
    thac0_32 = 10;
    thac0     = interpolate( ch->skill_level[COMBAT_ABILITY] , thac0_00, thac0_32 ) - GET_HITROLL(ch);

    
    victim_ac = (int) (GET_AC(victim) / 150);

	// caps AC at the standard D&d  max of -10 and 10
	if (victim_ac > 10)
		victim_ac = 10;
	if (victim_ac < -10 )
		victim_ac = -10;

    /* Give tired people a penalty to hit in a bonus to enemies AC */
    if ( ch->move <= ( 50 ) && !IS_NPC(ch))
    {
	act( AT_YELLOW, "You are FAR too tired to effectively fight", ch, NULL, victim, TO_CHAR    );                   
        victim_ac -= 4;
    }
    if ( victim->move <= ( 50 ) && !IS_NPC(victim))
    {
	act( AT_YELLOW, "You are FAR too tired to effectively fight", victim, NULL, ch, TO_CHAR    );                   
        victim_ac += 4;
    }

    /* if you can't see what's coming... */
    if ( !can_see( ch, victim ) )
       victim_ac += 4;

    if ( ch->race == RACE_DEFEL )
        victim_ac += 2; 

    if ( !IS_AWAKE ( victim ) )
        victim_ac += 5;
    
    /* Weapon proficiency bonus */
    victim_ac += prof_bonus/20;


	// second AC Cap -- after all modifications
	if (victim_ac > 10)
		victim_ac = 10;
	if (victim_ac < -10 )
		victim_ac = -10;

    diceroll = number_range( 1,20 );

    if ( diceroll == 1
    || ( diceroll < 20 && diceroll < thac0 - victim_ac ) )
    {
	//missed!
	return FALSE;
    }
    return TRUE;
}



/*
 * Check to see if weapon is poisoned.
 */
bool is_wielding_poisoned( CHAR_DATA *ch )
{
         OBJ_DATA *obj;
         if(!dual_flip)
         {
            if ( ( obj = get_eq_char( ch, WEAR_WIELD ) 	)
            &&   (IS_SET( obj->extra_flags, ITEM_POISONED) )	)
                  return TRUE;
         }
         else
         {
            if ( ( obj = get_eq_char( ch, WEAR_DUAL_WIELD) )
            &&   (IS_SET( obj->extra_flags, ITEM_POISONED) )       )
                  return TRUE;
         }
         return FALSE;
}

/*
 * hunting, hating and fearing code				-Thoric
 */
bool is_hunting( CHAR_DATA *ch, CHAR_DATA *victim )
{
    if ( !ch->hunting || ch->hunting->who != victim )
      return FALSE;
    
    return TRUE;    
}

bool is_hating( CHAR_DATA *ch, CHAR_DATA *victim )
{
    if ( !ch->hating || ch->hating->who != victim )
      return FALSE;
    
    return TRUE;    
}

bool is_fearing( CHAR_DATA *ch, CHAR_DATA *victim )
{
    if ( !ch->fearing || ch->fearing->who != victim )
      return FALSE;
    
    return TRUE;    
}

void stop_hunting( CHAR_DATA *ch )
{
    if ( ch->hunting )
    {
	STRFREE( ch->hunting->name );
	DISPOSE( ch->hunting );
	ch->hunting = NULL;
    }
    return;
}

void stop_hating( CHAR_DATA *ch )
{
    if ( ch->hating )
    {
	STRFREE( ch->hating->name );
	DISPOSE( ch->hating );
	ch->hating = NULL;
    }
    return;
}

void stop_fearing( CHAR_DATA *ch )
{
    if ( ch->fearing )
    {
	STRFREE( ch->fearing->name );
	DISPOSE( ch->fearing );
	ch->fearing = NULL;
    }
    return;
}

void start_hunting( CHAR_DATA *ch, CHAR_DATA *victim )
{
    if ( ch->hunting )
      stop_hunting( ch );

    CREATE( ch->hunting, HHF_DATA, 1 );
    ch->hunting->name = QUICKLINK( victim->name );
    ch->hunting->who  = victim;
    return;
}

void start_hating( CHAR_DATA *ch, CHAR_DATA *victim )
{
    if ( ch->hating )
      stop_hating( ch );

    CREATE( ch->hating, HHF_DATA, 1 );
    ch->hating->name = QUICKLINK( victim->name );
    ch->hating->who  = victim;
    return;
}

void start_fearing( CHAR_DATA *ch, CHAR_DATA *victim )
{
    if ( ch->fearing )
      stop_fearing( ch );

    CREATE( ch->fearing, HHF_DATA, 1 );
    ch->fearing->name = QUICKLINK( victim->name );
    ch->fearing->who  = victim;
    return;
}


int max_fight( CHAR_DATA *ch )
{
    return 8;
}

/*
 * Control the fights going on.
 * Called periodically by update_handler.
 * Many hours spent fixing bugs in here by Thoric, as noted by residual
 * debugging checks.  If you never get any of these error messages again
 * in your logs... then you can comment out some of the checks without
 * worry.
 */
void violence_update( void )
{
    char buf[MAX_STRING_LENGTH];
    CHAR_DATA *ch;
    CHAR_DATA *lst_ch;
    CHAR_DATA *victim;
    CHAR_DATA *rch, *rch_next;
    AFFECT_DATA *paf, *paf_next;
    TIMER	*timer, *timer_next;
    ch_ret     retcode;
    SKILLTYPE	*skill;

    lst_ch = NULL;
    for ( ch = last_char; ch; lst_ch = ch, ch = gch_prev )
    {
	set_cur_char( ch );

	if ( ch == first_char && ch->prev )
	{
	   bug( "ERROR: first_char->prev != NULL, fixing...", 0 );
	   ch->prev = NULL;
	}

	gch_prev	= ch->prev;

   if ( gch_prev && gch_prev->next != ch )
   {
       sprintf( buf, "FATAL: violence_update: %s->prev->next doesn't point to ch.",
		ch->name );
	    bug( buf, 0 );	    
	    bug( "Short-cutting here", 0 );
	    ch->prev = NULL;
	    gch_prev = NULL;
	    do_shout( ch, "Thoric says, 'Prepare for the worst!'" );
	}

	/*
	 * See if we got a pointer to someone who recently died...
	 * if so, either the pointer is bad... or it's a player who
	 * "died", and is back at the healer...
	 * Since he/she's in the char_list, it's likely to be the later...
	 * and should not already be in another fight already
	 */
	if ( char_died(ch) )
	    continue;

	/*
	 * See if we got a pointer to some bad looking data...
	 */
	if ( !ch->in_room || !ch->name )
	{
	    log_string( "violence_update: bad ch record!  (Shortcutting.)" );
	    sprintf( buf, "ch: %d  ch->in_room: %d  ch->prev: %d  ch->next: %d",
	    	(int) ch, (int) ch->in_room, (int) ch->prev, (int) ch->next );
	    log_string( buf );
	    log_string( lastplayercmd );
	    if ( lst_ch )
	      sprintf( buf, "lst_ch: %d  lst_ch->prev: %d  lst_ch->next: %d",
	      		(int) lst_ch, (int) lst_ch->prev, (int) lst_ch->next );
	    else
	      strcpy( buf, "lst_ch: NULL" );
	    log_string( buf );
	    gch_prev = NULL;
	    continue;
	}

        /*
         * Experience gained during battle deceases as battle drags on
         */
	if ( ch->fighting )
	  if ( (++ch->fighting->duration % 24) == 0 )
	    ch->fighting->xp = ((ch->fighting->xp * 9) / 10);

        if( !IS_NPC(ch) && ch->subclass == SUBCLASS_JEDI ) /* Jedi are not allowed evil alignments. */
            ch->alignment = URANGE( 400, ch->alignment, 1000 );
        if( !IS_NPC(ch) && (ch->subclass == SUBCLASS_SITH_HUNTER || ch->subclass == SUBCLASS_FALSE_PROPHET ) ) /* Sith are not allowed good alignments. */
            ch->alignment = URANGE( -1000, ch->alignment, -400 );

	for ( timer = ch->first_timer; timer; timer = timer_next )
	{
	    timer_next = timer->next;
	    if ( --timer->count <= 0 )
	    {
		if ( timer->type == TIMER_DO_FUN )
		{
		    int tempsub;

		    tempsub = ch->substate;
		    ch->substate = timer->value;
		    (timer->do_fun)( ch, "" );
		    if ( char_died(ch) )
		      break;
		    ch->substate = tempsub;
		}
		extract_timer( ch, timer );
	    }
	}

	if ( char_died(ch) )
	  continue;

	/*
	 * We need spells that have shorter durations than an hour.
	 * So a melee round sounds good to me... -Thoric
	 */
	for ( paf = ch->first_affect; paf; paf = paf_next )
	{
	      paf_next	= paf->next;
	      if ( paf->duration > 0 )
		paf->duration--;
	      else
	      if ( paf->duration < 0 )
		;
	      else
	      {
		  if ( !paf_next
		  ||    paf_next->type != paf->type
		  ||    paf_next->duration > 0 )
		  {
		      skill = get_skilltype(paf->type);
		      if ( paf->type > 0 && skill && skill->msg_off )
		      {
                          set_char_color( AT_WEAROFF, ch );
			  send_to_char( skill->msg_off, ch );
			  send_to_char( "\n\r", ch );
		      }
		  }
		  affect_remove( ch, paf );
	      }
	}
        update_pos( ch );
	
	if ( ( victim = who_fighting( ch ) ) == NULL
	||   IS_AFFECTED( ch, AFF_PARALYSIS ) )
	    continue;

        retcode = rNONE;

	if ( IS_SET(ch->in_room->room_flags, ROOM_SAFE ) )
	{
	   sprintf( buf, "violence_update: %s fighting %s in a SAFE room.",
	   	ch->name, victim->name );
	   log_string( buf );
	   stop_fighting( ch, TRUE );
	}
	else
	if ( IS_AWAKE(ch) && ch->in_room == victim->in_room )
	    retcode = multi_hit( ch, victim, TYPE_UNDEFINED );
	else
	    stop_fighting( ch, FALSE );

	if ( char_died(ch) )
	    continue;

	if ( retcode == rCHAR_DIED
	|| ( victim = who_fighting( ch ) ) == NULL )
	    continue;

	/*
	 *  Mob triggers
	 */
	rprog_rfight_trigger( ch );
	if ( char_died(ch) )
	    continue;
	mprog_hitprcnt_trigger( ch, victim );
	if ( char_died(ch) )
	    continue;
	mprog_fight_trigger( ch, victim );
	if ( char_died(ch) )
	    continue;

	/*
	 * Fun for the whole family!
	 */
	for ( rch = ch->in_room->first_person; rch; rch = rch_next )
	{
	    rch_next = rch->next_in_room;

	    if ( IS_AWAKE(rch) && !rch->fighting )
	    {
		/*
		 * PC's auto-assist others in their group.
		 */
		if ( !IS_NPC(ch) || IS_AFFECTED(ch, AFF_CHARM) )
		{
		    if ( ( !IS_NPC(rch) || IS_AFFECTED(rch, AFF_CHARM) )
		    &&   is_same_group(ch, rch) )
			multi_hit( rch, victim, TYPE_UNDEFINED );
		    continue;
		}

		/*
		 * NPC's assist NPC's of same type or 12.5% chance regardless.
		 */
		if ( IS_NPC(rch) && !IS_AFFECTED(rch, AFF_CHARM)
		&&  !IS_SET(rch->act, ACT_NOASSIST) )
		{
		    if ( char_died(ch) )
			break;
		    if ( rch->pIndexData == ch->pIndexData
		    ||   number_bits( 3 ) == 0 )
		    {
			CHAR_DATA *vch;
			CHAR_DATA *target;
			int number;

			target = NULL;
			number = 0;			for ( vch = ch->in_room->first_person; vch; vch = vch->next )
			{
			    if ( can_see( rch, vch )
			    &&   is_same_group( vch, victim )
			    &&   number_range( 0, number ) == 0 )
			    {
				target = vch;
				number++;
			    }
			}

			if ( target )
			    multi_hit( rch, target, TYPE_UNDEFINED );
		    }
		}
	    }
	}
    }

    return;
}



/*
 * Do one group of attacks.
 */
ch_ret multi_hit( CHAR_DATA *ch, CHAR_DATA *victim, int dt )
{
    int     chance;
    int	    dual_bonus;
    bool    dual_wield = FALSE;
    ch_ret  retcode;
    sh_int  num_attacks = 1;
    OBJ_DATA *weapon;

    /* add timer if player is attacking another player */
    if ( !IS_NPC(ch) && !IS_NPC(victim) )
      add_timer( ch, TIMER_RECENTFIGHT, 20, NULL, 0 );

    if ( !IS_NPC( ch ) 
    &&   ch->hit > 0
    &&   ch->hit <= ch->wimpy
    &&   ch->wait == 0 )
    {
        do_flee( ch, "" );
        return rNONE;
    }
    else
    if ( !IS_NPC( ch )  && IS_SET( ch->act, PLR_FLEE ) )
    {
        do_flee( ch, "" );
        return rNONE;
    }

    ch->priority = MIN_PRIORITY;
    ch->balance  = MAX_BALANCE;

    /* The first attack is a freebie. */
    if ( (retcode = one_hit( ch, victim, dt )) != rNONE )
      return retcode;
   
    num_attacks--;
    /* So no extra attacks... */
    if ( who_fighting( ch ) != victim 
        || dt == gsn_backstab || dt == gsn_circle || dt == gsn_slice || dt == gsn_cheap)
	return rNONE;
	
    /* Very high chance of hitting compared to chance of going berserk */
    /* 40% or higher is always hit.. don't learn anything here though. */
    /* -- Altrag */
    chance = IS_NPC(ch) ? 100 : (get_skill_percent(ch, gsn_berserk)*5/2);
    if ( IS_AFFECTED(ch, AFF_BERSERK) && number_percent() < chance )
        num_attacks++;

    weapon = get_eq_char( ch, WEAR_WIELD );
    if( weapon && weapon->item_type == ITEM_WEAPON && weapon->value[3] > 0 && weapon->value[3] < top_weapon )
    {
       if( IS_SET( weapons_table[weapon->value[3]]->flags, WEAPON_DUAL_WIELDED) )
          dual_wield = TRUE;
       else
       {
          if( IS_SET( weapons_table[weapon->value[3]]->flags, WEAPON_TWOHANDED ) && ch->subclass == SUBCLASS_MERCENARY ) 
              dual_wield = TRUE;
          if( IS_OBJ_STAT( weapon, ITEM_TWO_HANDED) && ch->subclass == SUBCLASS_MERCENARY ) 
              dual_wield = TRUE;
       }
    }

    if ( get_eq_char( ch, WEAR_DUAL_WIELD ) || dual_wield )
    {
      dual_bonus = IS_NPC(ch) ? (ch->skill_level[COMBAT_ABILITY] / 10) : (get_skill_percent(ch, gsn_dual_wield) / 10);
      chance = IS_NPC(ch) ? ch->top_level : get_skill_percent(ch, gsn_dual_wield);
      if ( number_percent( ) < chance )
      {
	learn_from_success( ch, gsn_dual_wield );
        num_attacks++;
      }
      else
	learn_from_failure( ch, gsn_dual_wield );
    }
    else
      dual_bonus = 0;
    /* They do dual wield, with their fists :P */
    if(ch->subclass == SUBCLASS_MARTIST && get_eq_char(ch, WEAR_WIELD) == NULL)
    {
      dual_bonus = IS_NPC(ch) ? (ch->skill_level[COMBAT_ABILITY] / 10) : (get_skill_percent( ch, gsn_dual_wield) / 10);
      chance = IS_NPC(ch) ? ch->top_level : get_skill_percent(ch, gsn_dual_wield);
      if ( number_percent( ) < chance )
      {
        num_attacks++;
      }
      else
        learn_from_failure( ch, gsn_dual_wield );
    }
   
    if( ch->subclass == SUBCLASS_MARTIST )
       num_attacks++;
    if ( ch->move < 100 )
      dual_bonus = -20;
    /*
     * NPC predetermined number of attacks			-Thoric
     */
    if ( IS_NPC(ch) && ch->numattacks > 0 )
        num_attacks = ch->numattacks-1; /* NPC number of attacks takes precedence over skill based. */

   /*
    * Apply Bonus Attacks - Raijen
    */
    if ( ch->bonus_attacks != 0 )
        num_attacks += ch->bonus_attacks;

    if( !IS_NPC(ch) )
    {
       chance = (int) ((get_skill_percent(ch, gsn_second_attack)+(dual_bonus*1.5))/2);
       if ( number_percent( ) < chance )
       {
          num_attacks++;
          learn_from_success( ch, gsn_second_attack );
       }
       else
  	  learn_from_failure( ch, gsn_second_attack );
    
       chance = (int) ((get_skill_percent(ch, gsn_third_attack)+(dual_bonus*1.5))/2);
       if ( number_percent( ) < chance )
       {
 	  learn_from_success( ch, gsn_third_attack );
          num_attacks++;
       }
       else
  	  learn_from_failure( ch, gsn_third_attack );
   
       chance = (int) ((get_skill_percent(ch,gsn_fourth_attack)+(dual_bonus*1.5))/2);
       if ( number_percent( ) < chance )
       {
	  learn_from_success( ch, gsn_fourth_attack );
          num_attacks++;
       }
       else
 	  learn_from_failure( ch, gsn_fourth_attack );

       chance = (int) ((get_skill_percent(ch,gsn_fifth_attack)+(dual_bonus*1.5))/2);
       if ( number_percent( ) < chance )
       {
	   learn_from_success( ch, gsn_fifth_attack );
           num_attacks++;
       }
       else
  	   learn_from_failure( ch, gsn_fifth_attack );
    }
    /* Sometimes mobs get an extra attack. */
    if((retcode != rNONE || who_fighting( ch ) != victim) && IS_NPC(ch) )
    {
       chance = IS_NPC(ch) ? (int) (ch->top_level / 2) : 0;
       if ( number_percent( ) < chance )
          num_attacks++;
    }
    else
       retcode = rNONE;

    for( ; num_attacks > 0; num_attacks-- )
    {
       if ( who_fighting( ch ) != victim )
          return rNONE;

       if ( retcode != rNONE )
          return retcode;
       
       retcode = one_hit( ch, victim, dt );
    }

    /* Special attacks such as punch/kick */
    if( !char_died( victim ) && IS_NPC(ch) && ch->attacks != 0 )
    {
       int attacktype = 0;
       int cnt = 0;
       int x = 0;
        for ( ;; )
        {
           /* Allow the possibility the attack will not manifest */
           if( number_percent() < 10 )
           {
               attacktype = 0;
               break;
           }
           x = number_range( 0, 6 );
           attacktype = 1 << x;
           if ( IS_SET( ch->attacks, attacktype ) && attacktype != ATCK_BACKSTAB )
             break;
           /* Break to stop infinite loops */
           if ( cnt++ > 16 )
           {
             attacktype = 0;
             break;
           }
        }
        switch ( attacktype )
        {
          default:
            break;
          case ATCK_BITE:
            do_bite( ch, "" );
            retcode = global_retcode;
            break;
          case ATCK_CLAWS:
            do_claw( ch, "" );
            retcode = global_retcode;
            break;
          case ATCK_TAIL:
            do_tail( ch, "" );
            retcode = global_retcode;
            break;
          case ATCK_STING:
            do_sting( ch, "" );
            retcode = global_retcode;
            break;
          case ATCK_PUNCH:
            do_punch( ch, "" );
            retcode = global_retcode;
            break;
          case ATCK_KICK:
            do_kick( ch, "" );
            retcode = global_retcode;
            break;
          case ATCK_TRIP:
            attacktype = 0;
            break;
        }
    }
    return retcode;
}

/*
 * Weapon types, haus
 * Modified by Arcturus
 */
int weapon_prof_bonus_check( CHAR_DATA *ch, OBJ_DATA *wield, int *gsn_ptr )
{
    int bonus;
    int type, sn;
    bonus = 0;	*gsn_ptr = -1;
    if ( !IS_NPC(ch) && wield )   
    {
        if( wield->value[3] >= 0 && wield->value[3] < top_weapon )
        {
           sn = wield->value[3];
           type = weapons_table[sn]->type;
        }
        else
        {
           sn = -1;
           type = -1;
        }
	switch(type)
	{  /* Some gsns used multiples times. */
           default:                     *gsn_ptr = -1;                  break;
           case FWEAPON_NONE:           *gsn_ptr = gsn_unarmed;         break;
           case FWEAPON_AXE:            *gsn_ptr = gsn_vibroaxes;       break;
           case FWEAPON_BLADE:	        *gsn_ptr = gsn_vibro_blades;	break;
           case FWEAPON_LIGHTSABER:     *gsn_ptr = gsn_lightsabers;     break;
           case FWEAPON_WHIP:	        *gsn_ptr = gsn_whip;	        break;
           case FWEAPON_SLUGTHROWER:	*gsn_ptr = gsn_slugthrowers;	break;
           case FWEAPON_BLASTER:   	*gsn_ptr = gsn_blasters;	break;
           case FWEAPON_FLAMETHROWER:   *gsn_ptr = gsn_flamethrowers;   break;
           case FWEAPON_BLUDGEON:	*gsn_ptr = gsn_bludgeons;	break;
           case FWEAPON_BOWCASTER:	*gsn_ptr = gsn_bowcasters;	break;
           case FWEAPON_SWORD:   	*gsn_ptr = gsn_swords;	        break;
           case FWEAPON_SPEAR:	        *gsn_ptr = gsn_force_pikes;	break;
           case FWEAPON_FLECHETTE:      *gsn_ptr = gsn_flechettes;      break;
           case FWEAPON_IMPROVISED:     *gsn_ptr = gsn_improvised_weapons; break;
	}
    }
    if ( !IS_NPC(ch) && !wield )   
       *gsn_ptr = gsn_unarmed;
    if ( *gsn_ptr != -1 )
       bonus = (int) ( get_skill_percent(ch, *gsn_ptr) );
    if ( IS_NPC(ch) && wield )   
       bonus = get_trust(ch);
    return bonus;
}

/*
 * Calculate the tohit bonus on the object and return RIS values.
 * -- Altrag
 */
int obj_hitroll( OBJ_DATA *obj )
{
	int tohit = 0;
	AFFECT_DATA *paf;
	
	for ( paf = obj->pIndexData->first_affect; paf; paf = paf->next )
		if ( paf->location == APPLY_HITROLL )
			tohit += paf->modifier;
	for ( paf = obj->first_affect; paf; paf = paf->next )
		if ( paf->location == APPLY_HITROLL )
			tohit += paf->modifier;
	return tohit;
}

/*
 * Offensive shield level modifier
 */
sh_int off_shld_lvl( CHAR_DATA *ch, CHAR_DATA *victim )
{
    sh_int lvl;

    if ( !IS_NPC(ch) )		/* players get much less effect */
    {
	lvl = UMAX( 5, (ch->skill_level[ALTER_ABILITY])  );
	if ( number_percent() + (victim->skill_level[COMBAT_ABILITY] - lvl) < 35 )
	  return lvl;
	else
	  return 0;
    }
    else
    {
	lvl = ch->top_level;
	if ( number_percent() + (victim->skill_level[COMBAT_ABILITY] - lvl) < 70 )
	  return lvl;
	else
	  return 0;
    }
}

/*
 * Hit one guy once.
 */
ch_ret one_hit( CHAR_DATA *ch, CHAR_DATA *victim, int dt )
{
    OBJ_DATA *wield;
    int plusris;
    int dam;
    int	prof_bonus;
    int	prof_gsn = -1;
    ch_ret retcode = rNONE;
    bool crit;
    int wsn, type;
    bool ammo = FALSE;
   
    crit = FALSE;
    /*
     * Can't beat a dead char!
     * Guard against weird room-leavings.
     */
    if ( victim->position == POS_DEAD || ch->in_room != victim->in_room )
	return rVICT_DIED;

    /* Encumbrance is better here.... 
     * -Lajos
     */
    {
        int move;
        if ( !IS_AFFECTED(ch, AFF_FLYING)
        &&   !IS_AFFECTED(ch, AFF_FLOATING) )
           move = encumbrance( ch, movement_loss[UMIN(SECT_MAX-1, ch->in_room->sector_type)] );
        else
           move = encumbrance( ch, UMAX(1, movement_loss[UMIN(SECT_MAX-1, ch->in_room->sector_type)]/2 ) );
        if ( ch->move )
           ch->move = UMAX( 0, ch->move - move );
    }
     
    /*
     * Figure out the weapon doing the damage			-Thoric
     */
    if ( (wield = get_eq_char( ch, WEAR_DUAL_WIELD )) != NULL 
         && dt != gsn_backstab && dt != gsn_circle && dt != gsn_slice && dt != gsn_cheap)
    {
       if ( dual_flip == TRUE )
       {
	 dual_flip = FALSE;
	 wield = get_eq_char( ch, WEAR_WIELD );
       }
       else
	 dual_flip = TRUE;
    }
    else
    {
      wield = get_eq_char( ch, WEAR_WIELD );
      dual_flip = FALSE;
    }

    prof_bonus = weapon_prof_bonus_check( ch, wield, &prof_gsn );

    /* Weapon proficiency cap for PVP */
    if ( !IS_NPC(ch) && !IS_NPC(victim) )
        prof_bonus = URANGE(1, prof_bonus, 250 );

   if ( wield && wield->item_type == ITEM_WEAPON )
   {
       if( wield->value[3] >= 0 && wield->value[3] < top_weapon )
       {
           wsn = wield->value[3];
           type = weapons_table[wsn]->type;
           ammo = weapons_table[wsn]->requires_ammo;
       }
       else
       {
           wsn = -1;
           type = 0;
           ammo = FALSE;
       }
       if( dt == TYPE_UNDEFINED )
          dt = TYPE_HIT + wield->value[3];
    }
    else if ( dt == TYPE_UNDEFINED )
        dt = TYPE_HIT;

    if( !wield )
    {
      wsn = 0;
      type = FWEAPON_NONE;
      ammo = FALSE;
      ch->move -= 1;
    }
    else
      ch->move -= abs( wield->weight );
    if ( ch->move <= 0 )
      ch->move = 0;

    if ( !check_hit( ch, victim, prof_bonus) )
    {
	/* Miss. */
	if ( prof_gsn != -1 )
	  learn_from_failure( ch, prof_gsn );
	damage( ch, victim, 0, dt );
	tail_chain( );
	return rNONE;
    }

    if( ch->subclass == SUBCLASS_MERCENARY ) 
    {
       int crit_rate = 95;

       if( dt > TYPE_HIT )
       {
          /* Crit bonus for ranged weapons */
          if( !is_melee_weapon( dt - TYPE_HIT ) )
              crit_rate = 85;
       }
       else
       {  /* Bonus for thrown weapons */
          if( dt == gsn_throw          || dt == gsn_dagger_throwing || dt == gsn_axe_throwing
          ||  dt == gsn_spear_throwing || dt == gsn_saber_throwing  || dt == gsn_entangling_throw 
          ||  dt == gsn_snipe )
              crit_rate = 85;
       }
       if( number_percent() >= crit_rate )
           crit = TRUE;
       else
           crit = FALSE;
    } 
    else if(number_percent() >= 95)
        crit = TRUE;
    else
        crit = FALSE;
    
    /*
     * Hit.
     * Calc damage.
     * -- And calculate + apply Fatigue as well. -- Raijen
     *
     */

    if ( !wield )       /* dice formula fixed by Thoric */
	dam = number_range( ch->barenumdie, ch->baresizedie * ch->barenumdie );
    else
	dam = number_range( wield->value[1], wield->value[2] );
    /* Arcturus' version of an MA simply hits harder, :P, remind you of a weapon's damage? */
    /* Giving everyone but Duins a little 50 bump up for their disarmed bonuses. Think they'll notice? - Soul */    

    if( ch->subclass == SUBCLASS_MARTIST && !wield )
        dam = number_range( 350, 450 );
    /* Calculate Racial Unarmed Bonuses */
    if( ch->race == RACE_DEFEL && !wield)
        dam += number_range(125, 145);
    else if( ch->race == RACE_WOOKIEE && !wield)
        dam += number_range(105, 125);
    else if ( ch->race == RACE_NOGHRI && !wield )
        dam += number_range(85, 105);
    else if( ch->race == RACE_DUINUOGWUIN && !wield)
    {
       if(GET_AGE(ch) < 100)
         dam += number_range(35, 55);
       else if(GET_AGE(ch) >= 100 && GET_AGE(ch) <= 150)
         dam += number_range(55, 75);
       else if(GET_AGE(ch) >= 150)
         dam += number_range(75, 95);
    }
    /*
     * Bonuses.
     */     

    if ( prof_bonus )
      dam *= ( 1 + prof_bonus / 100 );

    dam += GET_DAMROLL(ch);
    
    if ( !IS_NPC(ch) && knows_skill( ch, gsn_enhanced_damage) )
    {
	dam += (int) (dam * get_skill_percent(ch, gsn_enhanced_damage) / 120);
	learn_from_success( ch, gsn_enhanced_damage );
    }
/* 
    dam += GET_DAMROLL(ch); 
 */

    /* What good is damplus for if it don't do shiT!
     * Well how about that, now it does.
     */
    if( IS_NPC(ch) )
      dam += ch->damplus;
    
    if ( !IS_AWAKE(victim) )
        dam *= 3;
    if ( dt == gsn_backstab )
        dam *= ((ch->skill_level[HUNTING_ABILITY] / 10));
    if ( dt == gsn_circle )
        dam *= ((ch->skill_level[HUNTING_ABILITY] / 20));    
    if ( (dt == gsn_backstab || dt == gsn_circle) && ch->subclass == SUBCLASS_STEALTH_HUNT)
        dam *= 1.5;

    plusris = 0;

    if ( wield )
    {
      if ( IS_SET( wield->extra_flags, ITEM_MAGIC ) )
        dam = ris_damage( victim, dam, RIS_MAGIC );
      else
        dam = ris_damage( victim, dam, RIS_NONMAGIC );
    
      /*
       * Handle PLUS1 - PLUS6 ris bits vs. weapon hitroll	-Thoric
       */
      /*
       * I don't really like plusris all that much with the games theme.
       * -Lajos
      plusris = obj_hitroll( wield );
       */
    }
    else
      dam = ris_damage( victim, dam, RIS_NONMAGIC );
    

    /* check for RIS_PLUSx 					-Thoric */
    /* Again, plusris disabled by Lajos 
    if ( dam )
    {
	int x, res, imm, sus, mod;

	if ( plusris )
	   plusris = RIS_PLUS1 << UMIN(plusris, 7);

	// initialize values to handle a zero plusris 
	imm = res = -1;  sus = 1;

	// find high ris 
	for ( x = RIS_PLUS1; x <= RIS_PLUS6; x <<= 1 )
	{
	   if ( IS_SET( victim->immune, x ) )
		imm = x;
	   if ( IS_SET( victim->resistant, x ) )
		res = x;
	   if ( IS_SET( victim->susceptible, x ) )
		sus = x;
	}
	mod = 10;
	if ( imm >= plusris )
	  mod -= 10;
	if ( res >= plusris )
	  mod -= 2;
	if ( sus <= plusris )
	  mod += 2;

	// check if immune 
	if ( mod <= 0 )
	  dam = -1;
	if ( mod != 10 )
	  dam = (dam * mod) / 10;
    }
    */

     switch( type )
     {
     case FWEAPON_SLUGTHROWER:
        if ( ammo )
        {
          if ( wield->value[4] < 1  && !check_speedload( ch, wield ) )
     	  { 
            act( AT_YELLOW, "$n points $p &w&Yat you but nothing happens.",  ch, wield, victim, TO_VICT    );
            act( AT_YELLOW, "*CLICK* ... $p&w&Y needs a new clip!", ch, wield, victim, TO_CHAR    );            
            if ( IS_NPC(ch) )
     	    {
     	        do_remove( ch, wield->name );
     	    }
            return rNONE;    	    
     	  }
 	  wield->value[4]--;
        }
        break;
     case FWEAPON_BLASTER:     
        if(  ammo )
        {
           int charge;

           switch( wield->blaster_setting )
           {
           case BLASTER_FULL:
     	       charge = 5;
               break;
           case BLASTER_HIGH:
               charge = 4;
     	       dam *= 0.80;
               break;
           case BLASTER_NORMAL:
               dam *= 0.60;
               charge = 3;
               break;
           case BLASTER_STUN:
               charge = 3;
               dam *= 0.10;
               break;
           case BLASTER_HALF:
     	       dam    *=  0.40;
     	       charge = 2;
               break;
           case BLASTER_LOW:
     	       dam *= 0.20;
     	       charge = 1;
               break;
           }     
           if ( wield->value[4] < charge  && !check_speedload( ch, wield ) )
           {
              act( AT_YELLOW, "$n points $p &w&Yat you but nothing happens.",  ch, wield, victim, TO_VICT    );
              act( AT_YELLOW, "*CLICK* ... $p &w&Yneeds a new ammunition cell!", ch, wield, victim, TO_CHAR    );        
              if ( IS_NPC(ch) )
              {
                 do_remove( ch, wield->name );
              }
              return rNONE;
           }
           else
              wield->value[4] -= charge;
        }
        break;
    case FWEAPON_FLAMETHROWER:
       if( ammo )
       {
          if(wield->value[4] < 1 && !check_speedload( ch, wield ) )
          {
             act( AT_YELLOW, "$n points his $p&w&Y at you, but the flame does not move.", ch, wield, victim, TO_VICT);
             act( AT_YELLOW, "You need to refuel $p&w&Y, it does not have a flame.", ch, wield, victim, TO_CHAR);
             if( IS_NPC(ch) )
             {
                do_remove( ch, wield->name );
             }
             return rNONE;
          }
          else
             wield->value[4]--;
       }
       break;
    case FWEAPON_LIGHTSABER:
        if( ammo )
        {
     	  if ( wield->value[4] < 1  && !check_speedload( ch, wield ) )
     	  { 
              act( AT_YELLOW, "$n waves $p's&w&Y handle around in the air.",  ch, wield, victim, TO_VICT    );
              act( AT_YELLOW, "You need to recharge $p&w&Y ... it seems to be lacking a blade.", ch, wield, victim, TO_CHAR    );            
              if ( IS_NPC(ch) )
     	      {
     	         do_remove( ch, wield->name );
     	      }  
     	    return rNONE;
     	  }
        }
        break;
    case FWEAPON_BOWCASTER:
        if( ammo )
        {
      	   if ( wield->value[4] < 1  && !check_speedload( ch, wield ) )
       	   { 
              act( AT_YELLOW, "$n points $p&w&Y at you but nothing happens.",  ch, wield, victim, TO_VICT    );
              act( AT_YELLOW, "*CLICK* ... $p&w&Y needs a new bolt cartridge!", ch, wield, victim, TO_CHAR    );            
              if ( IS_NPC(ch) )
       	      {
     	        do_remove( ch, wield->name );
     	      }
              return rNONE;    	    
     	   }
      	   else
              wield->value[4]--;
        }
        break;
    case FWEAPON_FLECHETTE:
       if( ammo )
       {
          if( wield->value[4] < 1 && !check_speedload( ch, wield ) )
          {
             act( AT_YELLOW, "$n points $p &w&Y at you but nothing happens.", ch, wield, victim, TO_VICT );
             act( AT_YELLOW, "*Click* ... $p&w&Y needs some flechettes!", ch, wield, victim, TO_CHAR );
             if( IS_NPC(ch) )
                do_remove( ch, wield->name );
             return rNONE;
          }
          else
             wield->value[4]--;
       }
       break;       
    case FWEAPON_SWORD:
    case FWEAPON_AXE:
    case FWEAPON_SPEAR:
    case FWEAPON_BLADE:
    default:
        if( ammo && wield && wield->value[4] < 1 && !check_speedload( ch, wield ) )
        {
           if(wield->value[4] < 1 )
           {
              act( AT_YELLOW, "$p&w&Y needs to be recharged.", ch, wield, victim, TO_CHAR );
              dam /= 2;
           }
           else
              wield->value[4]--;
        }
        break;
    }
    if ( dam <= 0 )
	dam = 1;

    if ( prof_gsn != -1 )
    {
      if ( dam > 0 )
        learn_from_success( ch, prof_gsn );
      else
        learn_from_failure( ch, prof_gsn );
    }

    if (ch->fstyle != 0 )
    {
	if ( number_percent() < 4 )
		learn_style(ch);
    }

    if( crit == TRUE )
    {
      dam *= 2;
      if(!IS_NPC(ch))
      {
         if(ch->subclass == SUBCLASS_BLADEMASTER && ( type == FWEAPON_LIGHTSABER || type == FWEAPON_SWORD || dt == gsn_slice ) )
            dam *= 1.5;
     }
     send_to_char("&RYou score a critical hit.&w\n\r", ch);
     act( AT_RED, "$n gets a critical hit.", ch, victim, NULL, TO_ROOM );
   }
   if ( (retcode = damage( ch, victim, dam, dt )) != rNONE )
     return retcode;
   if ( char_died(ch) )
     return rCHAR_DIED;
   if ( char_died(victim) )
     return rVICT_DIED;

   retcode = rNONE;
   if ( dam == 0 )
     return retcode;

/* weapon spells	-Thoric */
    if ( wield
    &&  !IS_SET(victim->immune, RIS_MAGIC)
    &&  !IS_SET(victim->in_room->room_flags, ROOM_NO_MAGIC) )
    {
	AFFECT_DATA *aff;
	
	for ( aff = wield->pIndexData->first_affect; aff; aff = aff->next )
	   if ( aff->location == APPLY_WEAPONSPELL
	   &&   IS_VALID_SN(aff->modifier)
	   &&   skill_table[aff->modifier]->spell_fun )
		retcode = (*skill_table[aff->modifier]->spell_fun) ( aff->modifier, (wield->level+3)/3, ch, victim );
	if ( retcode != rNONE || char_died(ch) || char_died(victim) )
		return retcode;
	for ( aff = wield->first_affect; aff; aff = aff->next )
	   if ( aff->location == APPLY_WEAPONSPELL
	   &&   IS_VALID_SN(aff->modifier)
	   &&   skill_table[aff->modifier]->spell_fun )
		retcode = (*skill_table[aff->modifier]->spell_fun) ( aff->modifier, (wield->level+3)/3, ch, victim );
	if ( retcode != rNONE || char_died(ch) || char_died(victim) )
		return retcode;
    }

    /*
     *   folks with blasters move and snipe instead of getting neatin up in one spot.
     */
     if ( IS_NPC(victim) && IS_SET( victim->act, ACT_SNIPER) )
     {
         OBJ_DATA *weapon;
         int type;

         weapon = get_eq_char( victim, WEAR_WIELD );                 
         if( weapon && weapon->value[3] >= 0 && weapon->value[3] < top_weapon )
         {
            type = weapons_table[weapon->value[3]]->type;
            if( (type == FWEAPON_BLASTER || type == FWEAPON_SLUGTHROWER || type == FWEAPON_BOWCASTER ) && get_cover( victim ) == TRUE )
            {
               start_hating( victim, ch );
	       start_hunting( victim, ch );
            }
         }
     }

    oprog_fight_handler( ch );     
    tail_chain( );
    return retcode;
}

/*
 * Calculate damage based on resistances, immunities and suceptibilities
 *					-Thoric
 */
sh_int ris_damage( CHAR_DATA *ch, int dam, int ris )
{
   sh_int modifier;

   modifier = 10;
   /* Immunity always takes precedence. */
   if ( IS_SET(ch->immune, ris ) )
     modifier -= 10;
   else if( IS_SET( ch->susceptible, ris ) )
     modifier += 6;
   if ( IS_SET(ch->resistant, ris ) )
     modifier -= 3;
   if ( modifier <= 0 )
     return -1;
   if ( modifier == 10 )
     return dam;
   return (dam * modifier) / 10;
}


/*
 * Inflict damage from a hit.
 */
ch_ret damage( CHAR_DATA *ch, CHAR_DATA *victim, int dam, int dt )
{
    char buf[MAX_STRING_LENGTH];
    char buf1[MAX_STRING_LENGTH];
    sh_int dameq;
    bool npcvict;
    bool loot;
    int  xp_gain;
    OBJ_DATA *damobj;
    ch_ret retcode = rNONE;
    sh_int dampmod;
    int init_gold, new_gold, gold_diff;
    int init_hit = victim->hit;
    retcode = rNONE;
    int sn, type;
    int attack = -1;
    int damtypes = 0;
    int damages[MAX_DAMAGE_TYPE];
    int newdam;   
    /* For blaster stunning */
    OBJ_DATA *weapon, *poison;
    bool blaster_stun = FALSE;
    bool fail;
    int chance;
    AFFECT_DATA af;
    bool poisoned = FALSE;
    int orig_dam = dam;
    double victpercent;

    if ( !ch )
    {
	bug( "Damage: null ch!", 0 );
	return rERROR;
    }
    if ( !victim )
    {
	bug( "Damage: null victim!", 0 );
	return rVICT_DIED;
    }

    if ( victim->position == POS_DEAD )
	return rVICT_DIED;

    npcvict = IS_NPC(victim);

    /*
     * Check damage types for RIS				-Thoric
     */
    if( dt >= TYPE_HIT && dt < TYPE_HERB )
    {
       sn = dt - TYPE_HIT;
       if( sn >= 0 && sn < top_weapon )
       {
          attack = get_attack( ch, sn );
          type = weapons_table[sn]->type;
       }
       else
       {
          attack = 0;
          sn = -1;
          type = 0;
       }
       if( dual_flip )
          weapon = get_eq_char( ch, WEAR_DUAL_WIELD );
       else
          weapon = get_eq_char( ch, WEAR_WIELD );
       if( weapon && type == FWEAPON_BLASTER && weapon->blaster_setting == BLASTER_STUN )
          blaster_stun = TRUE;

    }
    else
    {
       attack = 0;
       sn = -1;
       type = 0;
       weapon = NULL;
    }

    if ( dam && dt != TYPE_UNDEFINED )
    {
        if( sn == -1 )
        {  /* not weapon based, these never have multiple types. */
           if( dt == TYPE_EXPLOSIVE )
             dam = ris_damage(victim, dam, RIS_PIERCE);
           if(  IS_VALID_SN( dt )
             && skill_table[dt]->type == SKILL_SPELL )
             dam = ris_damage( victim, dam, RIS_MAGIC );
           else if( IS_VALID_SN( dt ) || IS_VALID_EXPLOSIVE( dt ) )
             dam = ris_damage( victim, dam, RIS_NONMAGIC );
	   if ( IS_FIRE(dt) )
	     dam = ris_damage(victim, dam, RIS_FIRE);
	   if ( IS_COLD(dt) )
	     dam = ris_damage(victim, dam, RIS_COLD);
	   if ( IS_ACID(dt) )
	     dam = ris_damage(victim, dam, RIS_ACID);
 	   if ( IS_ELECTRICITY(dt) )
	     dam = ris_damage(victim, dam, RIS_ELECTRICITY);
	   if ( IS_ENERGY(dt) )
	     dam = ris_damage(victim, dam, RIS_ENERGY);
	   if ( IS_DRAIN(dt) )
	     dam = ris_damage(victim, dam, RIS_DRAIN);
	   if ( IS_POISON(dt) )
           {
             poisoned = TRUE;
	     dam = ris_damage(victim, dam, RIS_POISON);
           }
           if( dt == gsn_dagger_throwing || dt == gsn_spear_throwing )
             dam = ris_damage( victim, dam, RIS_PIERCE );
           if( dt == gsn_axe_throwing )
             dam = ris_damage( victim, dam, RIS_SLASH );
           if( dt == gsn_throw )
             dam = ris_damage( victim, dam, RIS_BLUNT );
           if( dt == gsn_saber_throwing ) 
             dam = ris_damage( victim, dam, RIS_ENERGY );
        }
        else
        { /* weapon based, split damage over types */
           if( IS_SET( weapons_table[sn]->damtype[attack], RIS_FIRE ) )
              damtypes++;
           if( IS_SET( weapons_table[sn]->damtype[attack], DAM_COLD) )
              damtypes++;
           if( IS_SET( weapons_table[sn]->damtype[attack], DAM_ELECTRICITY) )
              damtypes++;
           if( IS_SET( weapons_table[sn]->damtype[attack], DAM_ENERGY) )
              damtypes++;
           if( IS_SET( weapons_table[sn]->damtype[attack], DAM_BLUNT) )
              damtypes++;
           if( IS_SET( weapons_table[sn]->damtype[attack], DAM_PIERCE) )
              damtypes++;
           if( IS_SET( weapons_table[sn]->damtype[attack], DAM_SLASH) )
              damtypes++;
           if( IS_SET( weapons_table[sn]->damtype[attack], DAM_ACID) )
              damtypes++;
           if( IS_SET( weapons_table[sn]->damtype[attack], DAM_POISON) )
           {
              poisoned = TRUE;
              damtypes++;
           }
           if( IS_SET( weapons_table[sn]->damtype[attack], DAM_DRAIN) )
              damtypes++;
           for( newdam = 0; newdam < MAX_DAMAGE_TYPE; newdam++ )
              damages[newdam] = 0;
           if( damtypes != 0 )
           {
              newdam = dam / damtypes;
              newdam = UMAX( 1, newdam );
              if( IS_SET( weapons_table[sn]->damtype[attack], DAM_FIRE) )
                damages[0] = ris_damage(victim, newdam, RIS_FIRE);
              if( IS_SET( weapons_table[sn]->damtype[attack], DAM_COLD) )
                damages[1] = ris_damage(victim, newdam, RIS_COLD);
              if( IS_SET( weapons_table[sn]->damtype[attack], DAM_ELECTRICITY) )
                damages[2] = ris_damage(victim, newdam, RIS_ELECTRICITY);
              if( IS_SET( weapons_table[sn]->damtype[attack], DAM_ENERGY) )
                damages[3] = ris_damage(victim, newdam, RIS_ENERGY);
              if( IS_SET( weapons_table[sn]->damtype[attack], DAM_BLUNT) )
                damages[4] = ris_damage(victim, newdam, RIS_BLUNT);
              if( IS_SET( weapons_table[sn]->damtype[attack], DAM_PIERCE) )
                damages[5] = ris_damage(victim, newdam, RIS_PIERCE);
              if( IS_SET( weapons_table[sn]->damtype[attack], DAM_SLASH) )
                damages[6] = ris_damage(victim, newdam, RIS_SLASH);
              if( IS_SET( weapons_table[sn]->damtype[attack], DAM_ACID) )
                damages[7] = ris_damage(victim, newdam, RIS_ACID);
              if( IS_SET( weapons_table[sn]->damtype[attack], DAM_POISON) )
                damages[8] = ris_damage(victim, newdam, RIS_POISON);
              if( IS_SET( weapons_table[sn]->damtype[attack], DAM_DRAIN) )
                damages[9] = ris_damage(victim, newdam, RIS_DRAIN);
              dam = 0;
              for(newdam = 0; newdam < MAX_DAMAGE_TYPE; newdam++ )        
                dam += damages[newdam];
           }
        }
	if ( dam == -1 )
	{
	    if ( (dt >= 0 && dt < top_sn) || (dt >= TYPE_EXPLOSIVE && dt < top_explosive) )
	    {
		bool found = FALSE;
		SKILLTYPE *skill = get_skilltype(dt);

		if ( skill->imm_char && skill->imm_char[0] != '\0' )
		{
		   act( AT_HIT, skill->imm_char, ch, NULL, victim, TO_CHAR );
		   found = TRUE;
		}
		if ( skill->imm_vict && skill->imm_vict[0] != '\0' )
		{
		   act( AT_HITME, skill->imm_vict, ch, NULL, victim, TO_VICT );
		   found = TRUE;
		}
		if ( skill->imm_room && skill->imm_room[0] != '\0' )
		{
		   act( AT_ACTION, skill->imm_room, ch, NULL, victim, TO_NOTVICT );
		   found = TRUE;
		}
		if ( found )
		   return rNONE;
	    }
	    dam = 0;
	}
    }

    /*
     * Damage modifiers.
     */

    /* Only use sanc/prot on non spells.
     * Spells are pretty weak as it is for the most part.
     */
    if(  IS_VALID_SN( dt )
    && skill_table[dt]->type == SKILL_SPELL )
    {
       if( IS_AFFECTED( victim, AFF_WARD_MAGIC ) )
           dam /= 2;
    }
    else
    {
       if ( IS_AFFECTED(victim, AFF_SANCTUARY) )
           dam *= 0.5;
       if ( IS_AFFECTED(victim, AFF_PROTECT) )
           dam *= 0.75;
       if ( GET_DAMAGE_RESISTANCE(victim) > 0)
           dam = ( dam * ( 100 - UMIN(GET_DAMAGE_RESISTANCE(victim), 80 ) ) / 100 );
    }

    if( dam < 0 )
        dam = 0;

    if( type == FWEAPON_FLECHETTE && IS_DROID( victim ) )
        dam /= 2;

    if ( dam && npcvict && ch != victim && ch != supermob && victim != supermob )
    {
	if ( !IS_SET( victim->act, ACT_SENTINEL ) )
 	{
	   if ( victim->hunting )
	   {
	     if ( victim->hunting->who != ch )
	     {
		STRFREE( victim->hunting->name );
		victim->hunting->name = QUICKLINK( ch->name );
		victim->hunting->who  = ch;
	     }
           }
	   else
	     start_hunting( victim, ch );
	}

      if ( victim->hating )
      {
	if ( victim->hating->who != ch )
	{
	   STRFREE( victim->hating->name );
	   victim->hating->name = QUICKLINK( ch->name );
	   victim->hating->who  = ch;
	}
      }
      else
	start_hating( victim, ch );
    }

    if ( victim != supermob && victim != ch )
    {
	/*
	 * Certain attacks are forbidden.
	 * Most other attacks are returned.
	 */
	if ( is_safe( ch, victim ) )
	    return rNONE;

	if ( victim->position > POS_STUNNED && ch != supermob )
	{
	    if ( !victim->fighting )
		set_fighting( victim, ch );
	    if ( victim->fighting )
		victim->position = POS_FIGHTING;
	    if ( !ch->fighting )
		set_fighting( ch, victim );

	    /*
	     * If victim is charmed, ch might attack victim's master.
	     */
	    if ( IS_NPC(ch)
	    &&   npcvict
	    &&   IS_AFFECTED(victim, AFF_CHARM)
	    &&   victim->master
	    &&   victim->master->in_room == ch->in_room
	    &&   number_bits( 3 ) == 0 )
	    {
		stop_fighting( ch, FALSE );
		retcode = multi_hit( ch, victim->master, TYPE_UNDEFINED );
		return retcode;
	    }
	}

	/*
	 * More charm stuff.
	 */
	if ( victim->master == ch )
	    stop_follower( victim );
   
        /*
         * Inviso attacks ... not.
         */
        if ( IS_AFFECTED(ch, AFF_INVISIBLE) && ch->race != RACE_DEFEL )
        {
           affect_strip( ch, gsn_invis );
           affect_strip( ch, gsn_mass_invis );
           REMOVE_BIT( ch->affected_by, AFF_INVISIBLE );
           act( AT_MAGIC, "$n fades into existence.", ch, NULL, NULL, TO_ROOM );
        }

        /* Take away Hide */
        if ( IS_AFFECTED(ch, AFF_HIDE) )
            REMOVE_BIT(ch->affected_by, AFF_HIDE);

        /*
         * Check for disarm, trip, parry, and dodge.
         */
  	if ( dt >= TYPE_HIT && dt < TYPE_HERB )
	{
	    if ( IS_NPC(ch)
	    &&   IS_SET( ch->attacks, DFND_DISARM )
	    &&   number_percent( ) < ch->skill_level[COMBAT_ABILITY] / 2 )
		disarm( ch, victim );

	    if ( IS_NPC(ch)
	    &&   IS_SET( ch->attacks, ATCK_TRIP )
	    &&   number_percent( ) < ch->skill_level[COMBAT_ABILITY] )
		trip( ch, victim );
	    if ( check_parry(ch, victim, type, attack, sn ) )
	    {
                int dchance = 0;

                dchance = IS_NPC(victim) ? 0
                                         : get_skill_percent(victim, gsn_deflect);
                if(dchance && !IS_NPC(victim))
                {
                   OBJ_DATA * victwield;
                   int victtype;
                   if( type != FWEAPON_BLASTER )
                      return rNONE;
                   victwield = get_eq_char(victim, WEAR_WIELD); 
                   if( victwield && victwield->value[3] >= 0 && victwield->value[3] < top_weapon )
                       victtype = weapons_table[victwield->value[3]]->type;
                   else
                       victtype = -1;
                   if( victtype != FWEAPON_LIGHTSABER )
                   {
                       victwield = get_eq_char( victim, WEAR_DUAL_WIELD );
                       if( victwield && victwield->value[3] >= 0 && victwield->value[3] < top_weapon )
                          victtype = weapons_table[victwield->value[3]]->type;
                       else
                          victtype = -1;
                       if(victtype != FWEAPON_LIGHTSABER)
                          return rNONE;
                   } 
                   dchance /= 2;
                   if(number_percent( ) < dchance)
                   {
                      act( AT_SKILL, "You deflect the attack with $p.",  ch, victwield, victim, TO_VICT    );
                      act( AT_SKILL, "$N deflects your attack with $p.", ch, victwield, victim, TO_CHAR    );
                      damage(victim, ch, orig_dam, dt);
                      learn_from_success(victim, gsn_deflect);
                   }
                   else
                      learn_from_failure( victim, gsn_deflect );
                }
        	return rNONE;
            }
	    if ( check_dodge(ch, victim, type, attack, sn ) || check_duck( ch, victim, type, attack, sn ) )
		return rNONE;
	}

        /*
         * Check control panel settings and modify damage
         */
        if ( IS_NPC(ch) )
        {
           if ( npcvict )
             dampmod = sysdata.dam_mob_vs_mob;
           else
             dampmod = sysdata.dam_mob_vs_plr;
        }
        else
        {
           if ( npcvict )
             dampmod = sysdata.dam_plr_vs_mob;
           else
             dampmod = sysdata.dam_plr_vs_plr;
        }

        if ( dampmod > 0 )
           dam = ( dam * dampmod ) / 100;

        if ( dam < 0 )
           dam = 0;

       /* The autoinjector by Lajos, suggested by Soul */
       if( dam && knows_skill( victim, gsn_auto_inject ) ) 
       {
           if( victim->max_hit > 0 ) 
               victpercent = ( 100 * victim->hit ) / victim->max_hit;
           else
               victpercent = -1;
           if( victpercent < 30 ) /* Activate beyond this point */
           {
               OBJ_DATA *inoculator;
              
               inoculator = get_eq_char( victim, WEAR_DATAJACK ); /* Only works for datajacks */
               if( inoculator != NULL  && inoculator->item_type == ITEM_INOCULATOR )
               {   
                   if ( inoculator->value[1] != 0 || inoculator->value[3] != 0) /* Only works if the inoculator is loaded */
                   {
                       int counter;
                       ch_printf( victim, "%s activates directly into your bloodstream.\n\r", inoculator->short_descr);
                       sprintf( buf , "%s compacts into $n.", inoculator->short_descr );
                       act( AT_ACTION, buf, victim, NULL, victim, TO_ROOM );
                       --inoculator->value[0];
                       retcode = rNONE;
                       if( inoculator->value[1] > 0 && IS_VALID_MEDICINE( inoculator->value[1] ) )
                           retcode = obj_cast_spell( inoculator->value[1] + TYPE_MEDICINE, inoculator->value[2], victim, victim, NULL );
                       if( retcode != rVICT_DIED && inoculator->value[3] > 0 && IS_VALID_MEDICINE( inoculator->value[3] ) )
                           retcode = obj_cast_spell( inoculator->value[3] + TYPE_MEDICINE, inoculator->value[4], victim, victim, NULL );
                       if(inoculator->value[0] < 1)
                       send_to_char("The valve no longer has enough pressure to compact.\n\r", victim);
                       for( counter = 1; counter < 5; counter++ ) /* Empty the shot */
                           inoculator->value[counter] = 0;
                   }
               }
           }        
       }

       /* Better placement of blaster stunning code 
        * -Lajos
        */
       if( blaster_stun && dam )
       {
          fail = FALSE;
          chance = ris_save( victim, UMIN(dam/4, 100) , RIS_PARALYSIS );
          if ( chance == 1000 )
              fail = TRUE;
          else
              fail = saves_para_petri( chance, victim );
          if ( victim->was_stunned > 0 )
          {
              fail = TRUE;
              victim->was_stunned--;
          }
          chance = UMIN(chance, 95) - UMIN((int)(get_curr_con(victim)*1.5), 50) - get_curr_lck(victim)/2;
          /* harder for player to stun another player */
          if ( !IS_NPC(ch) && !IS_NPC(victim) )
              chance -= sysdata.stun_plr_vs_plr;
          else
              chance -= sysdata.stun_regular;
          chance = URANGE( 5, chance, 95 );
          if ( !fail && number_percent( ) < chance )
          {
             WAIT_STATE( victim, PULSE_VIOLENCE );
             act( AT_BLUE, "Blue rings of energy from $p &w&Bknock you down leaving you stunned!", ch, weapon, victim, TO_VICT );
             act( AT_BLUE, "Blue rings of energy from $p &w&Bstrike $N, leaving $M stunned!", ch, weapon, victim, TO_CHAR );
             act( AT_BLUE, "Blue rings of energy from $p &w&Bhit $N, leaving $M stunned!", ch, weapon, victim, TO_NOTVICT );
             stop_fighting( victim, TRUE );
             if ( !IS_AFFECTED( victim, AFF_PARALYSIS ) )
             {
                 af.type      = gsn_stun;
                 af.location  = APPLY_AC;
                 af.modifier  = 2000;
                 af.duration  = number_range( 5, 10 );
                 af.bitvector = AFF_PARALYSIS;
                 affect_to_char( victim, &af );
                 update_pos( victim );
             }
          }
          else
          {
              act( AT_BLUE, "Blue rings of energy from $p &w&Bhit you but have little effect", victim, weapon, ch, TO_CHAR );
              act( AT_BLUE, "Blue rings of energy from $p &w&Bhit $N, but nothing seems to happen!", ch, weapon, victim, TO_CHAR );
              act( AT_BLUE, "Blue rings of energy from $p &w&Bhit $N, but nothing seems to happen!", ch, weapon, victim, TO_NOTVICT );
          }
       }

       /*
        * Code to handle equipment getting damaged, and also support  -Thoric
        * bonuses/penalties for having or not having equipment where hit
        */
        if (dam > 10 && dt != TYPE_UNDEFINED && (IS_NPC(ch) && number_percent() >= 95))
        {
           /* get a random body eq part */
           dameq  = number_range(WEAR_LIGHT, WEAR_TRINKET);
           damobj = get_eq_char(victim, dameq);
           if ( damobj )
           {
             OBJ_DATA *tmp;
             if(dameq == WEAR_EYES && ((tmp = get_eq_char(victim, WEAR_HEAD)) != NULL ))
                 damobj = tmp;
             set_cur_obj(damobj);
             damage_obj(damobj);
             dam -= 5;  /* add a bonus for having something to block the blow */
           }
           else
             dam += 5;  /* add penalty for bare skin! */
        }
        /* draining damage types tend to heal the caster. */
        if( IS_DRAIN( dt ) || 
          ( sn != -1 && IS_SET( weapons_table[sn]->damtype[attack], DAM_DRAIN ) ) )
        {
          if( (int) ch->hit + dam > ch->max_hit )
             ch->hit = ch->max_hit;
          else
             ch->hit      += dam;
        }
        dam_message( ch, victim, dam, dt, attack );
    }
    /*
     * Hurt the victim.
     * Inform the victim of his new state.
     */
    victim->hit -= dam;

    /* Now inflict the poisons */
    if ( dam > 0 && dt > TYPE_HIT && weapon 
    &&  IS_OBJ_STAT( weapon, ITEM_POISONED ) )
    {
        if( weapon->first_content )
        {
           for( poison = weapon->first_content; poison; poison = poison->next )
           {
                if( poison->item_type == ITEM_POTION || poison->item_type == ITEM_SHOT || poison->item_type == ITEM_ELIXIR )
                    break;
           }
           if( poison != NULL )
           {
               act( AT_RED, "The poison from $p enters penetrates $N's nervous system.", ch, weapon, victim, TO_CHAR );
               if( poison->item_type == ITEM_POTION )
               { 
                   if( retcode == rNONE && IS_VALID_SN( poison->value[1] ) )
                       retcode = obj_cast_spell( poison->value[1], poison->value[0], ch, victim, NULL );
                   if( retcode == rNONE && IS_VALID_SN( poison->value[2] ) )
                        retcode = obj_cast_spell( poison->value[2], poison->value[0], ch, victim, NULL );
                   if( retcode == rNONE && IS_VALID_SN( poison->value[3] ) )
                        retcode = obj_cast_spell( poison->value[3], poison->value[0], ch, victim, NULL );
               }
               if( poison->item_type == ITEM_SHOT || poison->item_type == ITEM_ELIXIR )
               {
                   if( poison->value[0] > 0 && IS_VALID_MEDICINE( poison->value[0] ) )
                       retcode = obj_cast_spell( poison->value[0] + TYPE_MEDICINE, poison->value[1], ch, victim, NULL );
                   if( retcode != rVICT_DIED && poison->value[2] > 0 && IS_VALID_MEDICINE( poison->value[2] ) )
                       retcode = obj_cast_spell( poison->value[2] + TYPE_MEDICINE, poison->value[3], ch, victim, NULL );
               }
               obj_from_obj( poison );
               extract_obj ( poison );
           }
        }
        REMOVE_BIT( weapon->extra_flags, ITEM_POISONED );
    }

    if ( dam > 0 && poisoned
    && !IS_AFFECTED( victim, AFF_POISON )
    && !IS_SET( victim->immune, RIS_POISON )
    && !saves_poison_death( URANGE( 1, dam, 150), victim ) )
    {
        AFFECT_DATA af;
        af.type      = gsn_poison;
        af.duration  = 20;
        af.location  = APPLY_STR;
        af.modifier  = -2;
        af.bitvector = AFF_POISON;
        affect_join( victim, &af );
        victim->mental_state = URANGE( 20, victim->mental_state + 2, 100 );
    }
    /* Special encumbrance code */

    if( sn != -1 && dam )
    {
       if( IS_SET(weapons_table[sn]->flags, WEAPON_ENCUMBER_5 ) )
          victim->move -= !IS_NPC(victim) ? encumbrance(victim, dam)*5 
                                          : encumbrance(victim, dam) * 2.5;
       else if (IS_SET( weapons_table[sn]->flags, WEAPON_ENCUMBER_3) )
          victim->move -= !IS_NPC(victim) ? encumbrance(victim, dam)*3
                                          : encumbrance(victim, dam) * 1.5;
       else if (IS_SET( weapons_table[sn]->flags, WEAPON_ENCUMBER_1) )
          victim->move -= !IS_NPC(victim) ? encumbrance(victim, dam)
                                          : encumbrance(victim, dam) * 0.5;
       victim->move = UMAX( 0, victim->move );
    }

    if( dt == gsn_entangling_throw && dam )
    {
       AFFECT_DATA af;
       af.type = gsn_entangling_throw;
       af.duration = 8;
       af.location = APPLY_DEX;
       af.modifier = -6;
       af.bitvector = 0;
       affect_join( victim, &af );
       victim->move = UMAX( 0, (victim->move - encumbrance(victim, dam)) );
    }

    if( dt == gsn_haymaker && dam ) 
       victim->move = UMAX( 0, (victim->move - encumbrance(victim, 15)) );
    if( dt == gsn_bash && dam )
       victim->move = UMAX( 0, (victim->move - encumbrance(victim, 5)) );

    if( victim->move <= 0 && dam && !IS_AFFECTED( victim, AFF_PARALYSIS) ) /* Stun them */
    {
        if ( skill_table[gsn_stun]->hit_char && skill_table[gsn_stun]->hit_char[0] != '\0' )
            act( AT_ACTION, skill_table[gsn_stun]->hit_char, ch, NULL, victim, TO_CHAR );
        else
            act( AT_ACTION, "$N collapses onto the ground.", ch, NULL, victim, TO_CHAR );
        if ( skill_table[gsn_stun]->hit_vict && skill_table[gsn_stun]->hit_vict[0] != '\0' )
            act( AT_ACTION, skill_table[gsn_stun]->hit_vict, ch, victim, NULL, TO_VICT );
        else
            act( AT_ACTION, "The world seems to fade to black as you pass out.", ch, victim, NULL, TO_VICT );
        if ( skill_table[gsn_stun]->hit_room && skill_table[gsn_stun]->hit_room[0] != '\0' )
            act( AT_ACTION, skill_table[gsn_stun]->hit_room, ch, NULL, victim, TO_NOTVICT );
        else 
            act( AT_ACTION, "$N collapses onto the ground.", ch, NULL, victim, TO_NOTVICT );

        stop_fighting( victim, TRUE );
        if ( !IS_AFFECTED( victim, AFF_PARALYSIS ) )
        {
            af.type      = gsn_stun;
            af.location  = APPLY_AC;
            af.modifier  = 2000;
            af.duration  = number_range( 5, 10 );
            af.bitvector = AFF_PARALYSIS;
            affect_to_char( victim, &af );
            update_pos( victim );
        }
    }
    /*
     * Get experience based on % of damage done			-Thoric
     */
    if ( dam && ch != victim
    &&  !IS_NPC(ch) && ch->fighting && ch->fighting->xp )
    {
	xp_gain = (int) (xp_compute( ch, victim ) * 0.1 * dam) / victim->max_hit;
	gain_exp( ch, xp_gain, COMBAT_ABILITY );
    }

// send immortals to their recall and echo a congrats to their killer 
// ...but not by mobs
//
// - Raijen

    if ( !IS_NPC(victim)
    &&   victim->top_level >= LEVEL_IMMORTAL
    &&   victim->hit < 1 && IS_NPC(ch) )
       victim->hit = 1;



    if ( !IS_NPC(victim)
    &&   victim->top_level >= LEVEL_IMMORTAL
    &&   victim->hit < 1 && !IS_NPC(ch)  
    &&   victim != ch )
	{
		victim->hit = 1;
		char_from_room(victim);
		char_to_room( victim, get_room_index(wherehome(victim)) );
		sprintf( buf, "%s has defeated the immortal %s!", ch->name, victim->name);
		echo_to_all( AT_BLUE, buf,0 );
                stop_fighting( victim, TRUE );
                stop_fighting( ch, TRUE );
	}	


    if ( !IS_NPC(victim) &&   !IS_NPC(ch) )
    {
      if(  IS_SET(victim->pcdata->flags, PCFLAG_SPARRING )
      &&   IS_SET(ch->pcdata->flags, PCFLAG_SPARRING )
      &&   victim->hit < 1 && !(victim == ch) 
      && ( init_hit >= 1 ) )
      {
		victim->hit = 1;
         	stop_fighting( victim, TRUE );
         	stop_fighting( ch, TRUE );
		send_to_char( "&RYou have fallen in combat!\n\r",victim);
		send_to_char( "&GYou are the victor in honorable combat!\n\r",ch);
                if (ch->pcdata->status - victim->pcdata->status < 5)
                {
                   gain_honour (ch, 1);
                   loose_honour (victim, 1);
                }
 
               // Sparring by Raijen
	}	
    }

    /* Make sure newbies dont die */

    if (!IS_NPC(victim) && NOT_AUTHED(victim) && victim->hit < 1)
	victim->hit = 1;

    if ( !npcvict
    &&   get_trust(victim) >= LEVEL_IMMORTAL
    &&	 get_trust(ch)	   >= LEVEL_IMMORTAL
    &&   victim->hit < 1 )
	victim->hit = 1;
    update_pos( victim );

    switch( victim->position )
    {
    case POS_MORTAL:
	act( AT_DYING, "$n is mortally wounded, and will die soon, if not aided.",
	    victim, NULL, NULL, TO_ROOM );
	break;

    case POS_INCAP:
	act( AT_DYING, "$n is incapacitated and will slowly die, if not aided.",
	    victim, NULL, NULL, TO_ROOM );
	send_to_char( "&RYou are incapacitated and will slowly die, if not aided.\n\r",victim);
	break;

    case POS_STUNNED:
        if ( !IS_AFFECTED( victim, AFF_PARALYSIS ) )
        {
	  act( AT_ACTION, "$n is stunned, but will probably recover.",
	    victim, NULL, NULL, TO_ROOM );
	  send_to_char( "&RYou are stunned, but will probably recover.\n\r",victim);
	}
	break;

    case POS_DEAD:
	if ( (dt >= 0 && dt < top_sn) || (dt >= TYPE_EXPLOSIVE && dt <= top_explosive ))
	{
	    SKILLTYPE *skill = get_skilltype(dt);

	    if ( skill->die_char && skill->die_char[0] != '\0' )
	      act( AT_DEAD, skill->die_char, ch, NULL, victim, TO_CHAR );
	    if ( skill->die_vict && skill->die_vict[0] != '\0' )
	      act( AT_DEAD, skill->die_vict, ch, NULL, victim, TO_VICT );
	    if ( skill->die_room && skill->die_room[0] != '\0' )
	      act( AT_DEAD, skill->die_room, ch, NULL, victim, TO_NOTVICT );
	}
	if ( IS_NPC(victim) && IS_SET( victim->act, ACT_NOKILL )  )
	   act( AT_YELLOW, "$n flees for $s life ... barely escaping certain death!", victim, 0, 0, TO_ROOM );
	else if ( IS_NPC(victim) && IS_SET( victim->act, ACT_DROID )  )
	   act( AT_DEAD, "$n EXPLODES into many small pieces!", victim, 0, 0, TO_ROOM );
	else
	   act( AT_DEAD, "$n is DEAD!", victim, 0, 0, TO_ROOM );
	   send_to_char( "&WYou have been KILLED!\n\r", victim);
	break;

    default:
	if ( dam > victim->max_hit / 4 )
	{
	   act( AT_HURT, "That's going to leave a terrific scar!", victim, 0, 0, TO_CHAR );
	   if ( number_bits(3) == 0 )
		worsen_mental_state( ch, 1 );
	}
	if ( victim->hit < victim->max_hit / 4 )

	{
	   act( AT_DANGER, "You contort in agonizing pain, this could be the end!",
		victim, 0, 0, TO_CHAR );
	   if ( number_bits(2) == 0 )
		worsen_mental_state( ch, 1 );
	}
	break;
    }

    /*
     * Sleep spells and extremely wounded folks.
     */
    /* lets make NPC's not slaughter PC's, unless they're deadly fuckers */
    if ( !( IS_NPC(ch)     && IS_SET( ch->act, ACT_DEADLY ) )
    &&   !IS_AWAKE(victim) && !IS_AFFECTED( victim, AFF_PARALYSIS ) )
    {
	if ( victim->fighting
	&&   victim->fighting->who->hunting
	&&   victim->fighting->who->hunting->who == victim )
	   stop_hunting( victim->fighting->who );

	if ( victim->fighting
	&&   victim->fighting->who->hating
	&&   victim->fighting->who->hating->who == victim )
	   stop_hating( victim->fighting->who );

	stop_fighting( victim, TRUE );
    }
    
    if ( victim->hit <=0 && !IS_NPC(victim) && !IS_AFFECTED( victim, AFF_WARD_DEATH ) )
    {
       OBJ_DATA *obj;
       OBJ_DATA *obj_next;
       int cnt=0;
    
       REMOVE_BIT( victim->act, PLR_ATTACKER );
       
       stop_fighting( victim, TRUE );
       
       if ( ( obj = get_eq_char( victim, WEAR_DUAL_WIELD ) ) != NULL 
         && ( !IS_SET( obj->extra_flags, ITEM_NOREMOVE ) ) )
          unequip_char( victim, obj );
       if ( ( obj = get_eq_char( victim, WEAR_WIELD ) ) != NULL 
         && ( !IS_SET( obj->extra_flags, ITEM_NOREMOVE ) ) )
       {
          unequip_char( victim, obj ); 
          /* Just in case of noremove. */
          if( ( obj = get_eq_char( victim, WEAR_DUAL_WIELD ) ) != NULL )
            obj->wear_loc = WEAR_WIELD;
       }
       if ( ( obj = get_eq_char( victim, WEAR_HOLD ) ) != NULL 
         && ( !IS_SET( obj->extra_flags, ITEM_NOREMOVE ) ) )
          unequip_char( victim, obj );
       if ( ( obj = get_eq_char( victim, WEAR_MISSILE_WIELD ) ) != NULL )
          unequip_char( victim, obj );
       if ( ( obj = get_eq_char( victim, WEAR_LIGHT ) ) != NULL 
         && ( !IS_SET(obj->extra_flags, ITEM_NOREMOVE ) ) )
          unequip_char( victim, obj );
       
        for ( obj = victim->first_carrying; obj; obj = obj_next )
	{
	    obj_next = obj->next_content;
            if( IS_SET( obj->extra_flags, ITEM_NODROP ) )
                continue; /* Don't drop these. */
	    if ( obj->wear_loc == WEAR_NONE )
	    {
		if ( obj->pIndexData->progtypes & DROP_PROG && obj->count > 1 ) 
		{
		   ++cnt;
		   separate_obj( obj );
		   obj_from_char( obj );
		   if ( !obj_next )
		     obj_next = victim->first_carrying;
		}
		else
		{
		   cnt += obj->count;
		   obj_from_char( obj );
		}
		act( AT_ACTION, "$n drops $p.", victim, obj, NULL, TO_ROOM );
		act( AT_ACTION, "You drop $p.", victim, obj, NULL, TO_CHAR );
		obj = obj_to_room( obj, victim->in_room );
	    }
	}
         
       if ( IS_NPC( ch ) && !IS_NPC( victim ) )
       {   
           long lose_exp;    
           lose_exp = UMAX( ( victim->experience[COMBAT_ABILITY] - exp_level( victim->skill_level[COMBAT_ABILITY] ) ) , 0 );
           ch_printf( victim, "You lose %ld experience.\n\r", lose_exp ); 
           victim->experience[COMBAT_ABILITY] -= lose_exp; 
       }              
       add_timer( victim, TIMER_RECENTFIGHT, 100, NULL, 0 );
    }
       
    /*
     * Payoff for killing things.
     */
    if ( victim->position == POS_DEAD )
    {
	group_gain( ch, victim );
        
	if ( !npcvict )
	{
	    sprintf( log_buf, "%s killed by %s at %d",
		victim->name,
		(IS_NPC(ch) ? ch->short_descr : ch->name),
		victim->in_room->vnum );
	    log_string( log_buf );
	    to_channel( log_buf, CHANNEL_MONITOR, "Monitor", LEVEL_IMMORTAL );

	}
	else
	if ( !IS_NPC(ch) )		/* keep track of mob vnum killed */
	    add_kill( ch, victim );

	check_killer( ch, victim );

	if ( !IS_NPC(victim) || !IS_SET( victim->act, ACT_NOKILL )  )
	   loot = legal_loot( ch, victim );
        else
           loot = FALSE;
        
	set_cur_char(victim);
	raw_kill( ch, victim );
	victim = NULL;

	if ( !IS_NPC(ch) && loot )
	{
	   /* Autogold by Scryn 8/12 */
	    if ( IS_SET(ch->act, PLR_AUTOGOLD) )
	    {
		init_gold = ch->gold;
		do_get( ch, "credits corpse" );
		new_gold = ch->gold;
		gold_diff = (new_gold - init_gold);
		if (gold_diff > 0)
                {
                  sprintf(buf1,"%d",gold_diff);
		  do_split( ch, buf1 );
		} 
	    }
	    if ( IS_SET(ch->act, PLR_AUTOLOOT) )
		do_get( ch, "all corpse" );
	    else
		do_look( ch, "in corpse" );

	    if ( IS_SET(ch->act, PLR_AUTOSAC) )
		do_sacrifice( ch, "corpse" );
	}

	if ( IS_SET( sysdata.save_flags, SV_KILL ) )
	   save_char_obj( ch );
	return rVICT_DIED;
    }

    if ( victim == ch )
	return rNONE;

    /*
     * Take care of link dead people.
     */
    if ( !npcvict && !victim->desc && !victim->switched )
    {
	if ( number_range( 0, victim->wait ) == 0)
	{
	    do_flee( victim, "" );
	    do_flee( victim, "" );
	    do_flee( victim, "" );
	    do_flee( victim, "" );
	    do_flee( victim, "" );
	    do_hail( victim, "" );
	    do_quit( victim, "" );
	    return rNONE;
	}
    }

    /*
     * Wimp out?
     */
    if ( npcvict && dam > 0 )
    {
	if ( ( IS_SET(victim->act, ACT_WIMPY) && number_bits( 1 ) == 0
	&&   victim->hit < victim->max_hit / 2 )
	||   ( IS_AFFECTED(victim, AFF_CHARM) && victim->master
	&&     victim->master->in_room != victim->in_room ) )
	{
	    start_fearing( victim, ch );
	    stop_hunting( victim );
	    do_flee( victim, "" );
	}
    }

/*
    if ( !npcvict
    &&   victim->hit > 0
    &&   victim->hit <= victim->wimpy
    &&   victim->wait == 0 )
	do_flee( victim, "" );
    else
    if ( !npcvict && IS_SET( victim->act, PLR_FLEE ) )
	do_flee( victim, "" );
 */
    tail_chain( );
    return rNONE;
}

bool is_safe( CHAR_DATA *ch, CHAR_DATA *victim )
{
    if ( !victim )
        return FALSE;

    /* Thx Josh! */
    if ( who_fighting( ch ) == ch )
	return FALSE;
                 
    if ( IS_SET( victim->in_room->room_flags, ROOM_SAFE ) )
    {
	set_char_color( AT_MAGIC, ch );
	send_to_char( "You'll have to do that elswhere.\n\r", ch );
	return TRUE;
    }

    if ( get_trust(ch) > LEVEL_HERO )
            return FALSE;
 
    if ( IS_NPC(ch) || IS_NPC(victim) )
	return FALSE;


return FALSE;

}

/* checks is_safe but without the output 
   cuts out imms and safe rooms as well 
   for info only */

bool is_safe_nm( CHAR_DATA *ch, CHAR_DATA *victim )
{
    return FALSE;
}


/*
 * just verify that a corpse looting is legal
 */
bool legal_loot( CHAR_DATA *ch, CHAR_DATA *victim )
{
  /* pc's can now loot .. why not .. death is pretty final */
  if ( !IS_NPC(ch) )
     return TRUE;
  /* non-charmed mobs can loot anything */
  if ( IS_NPC(ch) && !ch->master )
    return TRUE;
 
  return FALSE;
 }

/*
see if an attack justifies a KILLER flag --- edited so that none do but can't 
murder a no pk person. --- edited again for planetary wanted flags -- well will be soon :p
 */
 
void check_killer( CHAR_DATA *ch, CHAR_DATA *victim )
{
   int x;
    
    /*
    * Charm-o-rama.
    */
    if ( IS_SET(ch->affected_by, AFF_CHARM) )
    {
	if ( !ch->master )
	{
	    char buf[MAX_STRING_LENGTH];

	    sprintf( buf, "Check_killer: %s bad AFF_CHARM",
		IS_NPC(ch) ? ch->short_descr : ch->name );
	    bug( buf, 0 );
	    affect_strip( ch, gsn_charm_person );
	    REMOVE_BIT( ch->affected_by, AFF_CHARM );
	    return;
	}

	/* stop_follower( ch ); */
	if ( ch->master )
	  check_killer( ch->master, victim );
    }
    
    if ( IS_NPC(victim) )
    {
	if ( !IS_NPC( ch ) )
	{
	  for ( x = 0; x < 32; x++ )
	  {
	      if ( IS_SET(victim->vip_flags , 1 << x ) )
	      {
                 if(!IS_AFFECTED(ch, AFF_DIPIMMUNITY))
                 {
	           SET_BIT(ch->pcdata->wanted_flags, 1 << x );
	           ch_printf( ch, "&YYou are now wanted on %s.&w\n\r", planet_flags[x] , victim->short_descr );
                 }
	      }
	  }      
	  if ( ch->pcdata->clan )
	    ch->pcdata->clan->mkills++;
	  ch->pcdata->mkills++;
	  ch->in_room->area->mkills++;
	}
	return;
    }
   
    if ( IS_NPC(ch) )
      if ( !IS_NPC(victim) )
	victim->in_room->area->mdeaths++;

    return;
}



/*
 * Set position of a victim.
 */
void update_pos( CHAR_DATA *victim )
{
    if ( !victim )
    {
      bug( "update_pos: null victim", 0 );
      return;
    }

    if ( victim->hit > 0 )
    {
        if ( IS_AFFECTED( victim, AFF_SLEEP ) && victim->position != POS_FIGHTING )
          victim->position = POS_SLEEPING;
        if( IS_SET( victim->immune, RIS_SLEEP ) && victim->position == POS_SLEEPING )
          victim->position = POS_RESTING;
	if ( victim->position <= POS_STUNNED )
	  victim->position = POS_STANDING;
	if ( IS_AFFECTED( victim, AFF_PARALYSIS ) )
	  victim->position = POS_STUNNED;
	return;
    }

    if ( IS_NPC(victim) || victim->hit <= -500 )
    {
	if ( victim->mount )
	{
	  act( AT_ACTION, "$n falls from $N.",
		victim, NULL, victim->mount, TO_ROOM );
	  REMOVE_BIT( victim->mount->act, ACT_MOUNTED );
	  victim->mount = NULL;
	}
	victim->position = POS_DEAD;
	return;
    }

	 if ( victim->hit <= -350 ) victim->position = POS_MORTAL;
    else if ( victim->hit <= -200 ) victim->position = POS_INCAP;
    else                            victim->position = POS_STUNNED;

    if( IS_AFFECTED( victim, AFF_WARD_DEATH ) )
    { 
      /* I live, you fucks.
       * -Lajos
       */
       if( victim->position <= POS_STUNNED )
           victim->position = POS_STANDING;
    }

    if ( victim->position > POS_STUNNED
    &&   IS_AFFECTED( victim, AFF_PARALYSIS ) )
      victim->position = POS_STUNNED;
    if( victim->position != POS_FIGHTING && victim->position > POS_SLEEPING && IS_AFFECTED( victim, AFF_SLEEP) )
      victim->position = POS_SLEEPING;
    if( victim->position <= POS_STUNNED )
    {
       if ( victim->mount )
       {
   	  act( AT_ACTION, "$n falls unconscious from $N.",
	  	  victim, NULL, victim->mount, TO_ROOM );
	  REMOVE_BIT( victim->mount->act, ACT_MOUNTED );
	  victim->mount = NULL;
       }
    }
    return;
}


/*
 * Start fights.
 */
void set_fighting( CHAR_DATA *ch, CHAR_DATA *victim )
{
    FIGHT_DATA *fight;
    if ( ch->fighting )
    {
	char buf[MAX_STRING_LENGTH];

	sprintf( buf, "Set_fighting: %s -> %s (already fighting %s)",
		ch->name, victim->name, ch->fighting->who->name );
	bug( buf, 0 );
	return;
    }
   
    /* Lets remove this for now...
    if ( IS_AFFECTED(ch, AFF_SLEEP) )
      affect_strip( ch, gsn_sleep );
     * -Lajos
     */
    /* Limit attackers -Thoric */
    if ( victim->num_fighting > max_fight(victim) )
    {
	send_to_char( "There are too many people fighting for you to join in.\n\r", ch );
	return;
    }

    CREATE( fight, FIGHT_DATA, 1 );
    fight->who	 = victim;
    fight->xp	 = (int) xp_compute( ch, victim );
    fight->align = align_compute( ch, victim );
    if ( !IS_NPC(ch) && IS_NPC(victim) )
      fight->timeskilled = times_killed(ch, victim);
    ch->num_fighting = 1;
    ch->fighting = fight;
    ch->position = POS_FIGHTING;
    victim->num_fighting++;
    if ( victim->switched )
    {
	send_to_char( "You are disturbed!\n\r", victim->switched );
	do_return( victim->switched, "" );
    }
    return;
}


CHAR_DATA *who_fighting( CHAR_DATA *ch )
{
    if ( !ch )
    {
	bug( "who_fighting: null ch", 0 );
	return NULL;
    }
    if ( !ch->fighting )
      return NULL;
    return ch->fighting->who;
}

void free_fight( CHAR_DATA *ch )
{
   if ( !ch )
   {
	bug( "Free_fight: null ch!", 0 );
	return;
   }
   if ( ch->fighting )
   {
     if ( !char_died(ch->fighting->who) )
       --ch->fighting->who->num_fighting;
     DISPOSE( ch->fighting );
   }
   ch->fighting = NULL;
   if ( ch->mount )
     ch->position = POS_MOUNTED;
   else
     ch->position = POS_STANDING;
   /* Berserk wears off after combat. -- Altrag */
   if ( IS_AFFECTED(ch, AFF_BERSERK) )
   {
     affect_strip(ch, gsn_berserk);
     set_char_color(AT_WEAROFF, ch);
     send_to_char(skill_table[gsn_berserk]->msg_off, ch);
     send_to_char("\n\r", ch);
   }
   if( is_affected( ch, gsn_battlecry ) )
   {
      affect_strip( ch, gsn_battlecry );

      if( skill_table[gsn_battlecry]->msg_off )
      {
         set_char_color( AT_WEAROFF, ch );
         send_to_char(skill_table[gsn_battlecry]->msg_off, ch );
         send_to_char("\n\r", ch );
      }
   } 

   return;
}


/*
 * Stop fights.
 */
void stop_fighting( CHAR_DATA *ch, bool fBoth )
{
    CHAR_DATA *fch;

    free_fight( ch );
    update_pos( ch );

    if ( !fBoth )   /* major short cut here by Thoric */
      return;

    for ( fch = first_char; fch; fch = fch->next )
    {
	if ( who_fighting( fch ) == ch )
	{
	    free_fight( fch );
	    update_pos( fch );
	}
    }
    return;
}



void death_cry( CHAR_DATA *ch )
{

    return;
}



void raw_kill( CHAR_DATA *ch, CHAR_DATA *victim )
{
    
    CHAR_DATA *victmp;
    
    char buf[MAX_STRING_LENGTH];
    char buf2[MAX_STRING_LENGTH];
    char arg[MAX_STRING_LENGTH];    
    OBJ_DATA *obj, *obj_next;
    SHIP_DATA *ship;
    ACCOUNT_DATA *account;
    bool account_only = FALSE;    
    WIZENT *wizard;
    HOME_DATA *home;

    wizard = get_wizent( victim );

    if ( !victim )
    {
      bug( "raw_kill: null victim!", 0 );
      return;
    }
    
    strcpy( arg , victim->name );
    if( victim->pcdata && victim->pcdata->account )
    {
       account = victim->pcdata->account;
       victim->pcdata->account = NULL;
    }
    else if( victim->pcdata && victim->pcdata->account_name )
    {
       account_only = TRUE;
       account = load_player_account_only( victim->pcdata->account_name );
    }
    else
       account = NULL;
    
    stop_fighting( victim, TRUE );

    if ( !IS_NPC(victim) )
        claim_disintigration( ch , victim );

/* Take care of polymorphed chars */
    if(IS_NPC(victim) && IS_SET(victim->act, ACT_POLYMORPHED))
    {
      char_from_room(victim->desc->original);
      char_to_room(victim->desc->original, victim->in_room);
      victmp = victim->desc->original;
      do_revert(victim, "");
      raw_kill(ch, victmp);
      return;
    }

    if ( victim->in_room && IS_NPC(victim) && victim->vip_flags != 0 && victim->in_room->area && victim->in_room->area->planet )
    {
       victim->in_room->area->planet->population--;
       victim->in_room->area->planet->population = UMAX( victim->in_room->area->planet->population , 0 );
       victim->in_room->area->planet->pop_support -= (float) ( 1 + 1 / (victim->in_room->area->planet->population + 1) );
       if ( victim->in_room->area->planet->pop_support < -100 )
          victim->in_room->area->planet->pop_support = -100;
    }

    if ( ch && victim && !IS_NPC(ch) && !IS_NPC(victim) )
    {
        if ( ch->pcdata->clan )
           ch->pcdata->clan->pkills++;
        ch->pcdata->pkills++;
        update_pos(victim);
        if ( victim->pcdata->clan )
          victim->pcdata->clan->pdeaths++;
    }
    
if ( !IS_NPC(victim) || !IS_SET( victim->act, ACT_NOKILL  ) )
    mprog_death_trigger( ch, victim );
    if ( char_died(victim) )
      return;

if ( !IS_NPC(victim) || !IS_SET( victim->act, ACT_NOKILL  ) )
    rprog_death_trigger( ch, victim );
    if ( char_died(victim) )
      return;

if ( !IS_NPC(victim) || ( !IS_SET( victim->act, ACT_NOKILL  ) && !IS_SET( victim->act, ACT_NOCORPSE ) ) )
    make_corpse( victim, ch );
else
{
    for ( obj = victim->last_carrying; obj; obj = obj_next )
    {
	obj_next = obj->prev_content;
	obj_from_char( obj );
	extract_obj( obj );
    }
}
    
/*  make_blood( victim ); */

    if ( IS_NPC(victim) )
    {
	victim->pIndexData->killed++;
	extract_char( victim, TRUE );
	victim = NULL;
	return;
    }

    set_char_color( AT_DIEMSG, victim );
/*    do_help(victim, "_DIEMSG_" ); */
    send_to_char( diemsg->text, victim );

/* swreality changes begin here */
    for ( ship = first_ship; ship; ship = ship->next )
    {
         if ( !str_cmp( ship->owner, victim->name ) )
         {
              STRFREE( ship->owner );
              ship->owner = STRALLOC( "" );
              STRFREE( ship->pilot );
              ship->pilot = STRALLOC( "" );
              STRFREE( ship->copilot );
              ship->copilot = STRALLOC( "" );             
              save_ship( ship );
         }
         else
         {
              if( !str_cmp( ship->pilot, victim->name ) )
              {
                 STRFREE( ship->pilot );
                 ship->pilot = STRALLOC( "");
              }
              if( !str_cmp( ship->copilot, victim->name ) )
              {
                 STRFREE( ship->copilot );
                 ship->copilot = STRALLOC( "");
              }
         }
    }

    if( auction->item )
    {
       if( auction->seller && victim == auction->seller )
       {
          sprintf (buf,"&Y&CSale of %s &Y&Chas been stopped due to seller death",auction->item->short_descr);
          talk_auction (buf);
          obj_to_char (auction->item, auction->seller);
          if ( IS_SET( sysdata.save_flags, SV_AUCTION ) )
             save_char_obj(auction->seller);

          if (auction->buyer != NULL && auction->buyer != auction->seller) /* return money to the buyer */
          {
             auction->buyer->gold += auction->bet;
             send_to_char ("Your money has been returned.\n\r",auction->buyer);
          }
          auction->buyer  = NULL;
          auction->seller = NULL;
          auction->item = NULL;
          auction->cur_auction = FALSE;
      }
      else if( auction->buyer && auction->buyer == victim )
      {
          sprintf (buf,"&Y&CSale of %s &Y&Chas been stopped due to current bidder death",auction->item->short_descr);
          talk_auction (buf);
          obj_to_char (auction->item, auction->seller);

          if ( IS_SET( sysdata.save_flags, SV_AUCTION ) )
             save_char_obj(auction->seller);
          auction->item   = NULL;
          auction->buyer  = NULL;
          auction->seller = NULL;
          auction->cur_auction = FALSE;
      }
    }

/*    
    if ( victim->plr_home )
    {
       sell_home( victim->plr_home );
       victim->plr_home = NULL;
    }
 */
    if( !IS_NPC(victim) )
    {  
       for( home = first_home; home; home = home->next )
       {
          if( !str_cmp( home->player, victim->name ) )
              sell_home( home );
       }
    }      
    if ( victim->pcdata && victim->pcdata->clan )
    {
       if ( !str_cmp( victim->name, victim->pcdata->clan->leader ) )
       {
          STRFREE( victim->pcdata->clan->leader );
          victim->pcdata->clan->leader = STRALLOC( "" );
       }    
    }
  if ( !victim )
  {
    DESCRIPTOR_DATA *d;
    
    /* Make sure they aren't halfway logged in. */
    for ( d = first_descriptor; d; d = d->next )
      if ( (victim = d->character) && !IS_NPC(victim)  )
        break;
    if ( d )
      close_socket( d, TRUE );
  }
  else        
  {
    int x, y;
    
    quitting_char = victim;
    save_char_obj( victim );
    update_roster( victim, REMOVE_ROSTER );
    saving_char = NULL;
    if( victim->desc )
    {
       victim->desc->connected = CON_ACCOUNT_PAGE;
       victim->pcdata->account = NULL;
       splash_account_page( victim->desc );
    }
    extract_char( victim, TRUE );
    for ( x = 0; x < MAX_WEAR; x++ )
	for ( y = 0; y < MAX_LAYERS; y++ )
	    save_equipment[x][y] = NULL;
  }
  
  sprintf( buf, "%s%c/%s", PLAYER_DIR, tolower(arg[0]),
          capitalize( arg ) );
  sprintf( buf2, "%s%c/%s", BACKUP_DIR, tolower(arg[0]),
          capitalize( arg ) );
  rename( buf, buf2 );
  
  sprintf( buf, "%s%c/%s.clone", PLAYER_DIR, tolower(arg[0]),
          capitalize( arg ) );
  sprintf( buf2, "%s%c/%s", PLAYER_DIR, tolower(arg[0]),
          capitalize( arg ) );
  rename( buf, buf2 );

  if( !find_pfile( arg ) )
  {
     if( account )
     {
         remove_player( account, arg );
         save_account( account );
     }
     else
     {
         bug( "raw_kill: unable to remove player %s from account.", arg );
     }
     if( wizard != NULL )
     {
         sprintf( buf, "%s%s", GOD_DIR, capitalize(arg) );
         if ( !remove( buf ) )
         {
             UNLINK ( wizard , first_wiz, last_wiz, next, last );
             DISPOSE( wizard );
             make_wizlist( );
         }
     }
  }

  if( account_only && account )
     free_account( account );

  return;

}



void group_gain( CHAR_DATA *ch, CHAR_DATA *victim )
{
    char buf[MAX_STRING_LENGTH];
    CHAR_DATA *gch;
    CHAR_DATA *lch;
    int xp;
    int xpg;
    int members;

    /*
     * Monsters don't get kill xp's or alignment changes.
     * Dying of mortal wounds or poison doesn't give xp to anyone!
     */
    if ( victim == ch )
	return;
    if( IS_NPC(ch) )
    {
      if( ch->master )
          group_gain(ch->master, victim );      
      return;
    }
    members = 0;
    
    for ( gch = ch->in_room->first_person; gch; gch = gch->next_in_room )
    {
	if ( is_same_group( gch, ch ) )
	    members++;
    }

    if ( members <= 0 )
    {
	bug( "Group_gain: members.", members );
	members = 1;
    }

    lch = ch->leader ? ch->leader : ch;

    for ( gch = ch->in_room->first_person; gch; gch = gch->next_in_room )
    {
	OBJ_DATA *obj;
	OBJ_DATA *obj_next;

	if ( !is_same_group( gch, ch ) )
	    continue;

	xp = (int) (xp_compute( gch, victim ) / members);

	gch->alignment = align_compute( gch, victim );


	xpg = xp;
	
	if ( !IS_NPC(gch) && IS_NPC(victim) && gch->pcdata && gch->pcdata->clan
	&& !str_cmp ( gch->pcdata->clan->name , victim->mob_clan ) )
	{
	     xp = 0;
	     sprintf( buf, "You receive no experience for killing your organizations resources.\n\r");
	     send_to_char( buf, gch );

	}
	else
	{
	   sprintf( buf, "You receive %d combat experience.\n\r", xpg );
	   send_to_char( buf, gch );
           gain_exp( gch, xpg , COMBAT_ABILITY );
	}
        
//      gain_exp( gch, xpg , COMBAT_ABILITY );
        
        if ( lch == gch && members > 1 )
        {
           xp = URANGE( MIN_EXP_WORTH, xp*members, UMAX( (exp_level( gch->skill_level[LEADERSHIP_ABILITY]+1) - exp_level(gch->skill_level[LEADERSHIP_ABILITY]) ), 500 ) );  
           sprintf( buf, "You get %d leadership experience for leading your group to victory.\n\r", xp ); 
	   send_to_char( buf, gch );
           gain_exp( gch, xp , LEADERSHIP_ABILITY );
        }   
              
	for ( obj = ch->first_carrying; obj; obj = obj_next )
	{
	    obj_next = obj->next_content;
	    if ( obj->wear_loc == WEAR_NONE )
		continue;

	    if ( ( IS_OBJ_STAT(obj, ITEM_ANTI_EVIL)    && IS_EVIL(ch)    )
	    ||   ( IS_OBJ_STAT(obj, ITEM_ANTI_GOOD)    && IS_GOOD(ch)    )
	    ||   ( IS_OBJ_STAT(obj, ITEM_ANTI_NEUTRAL) && IS_NEUTRAL(ch) ) )
	    {
		act( AT_MAGIC, "You are zapped by $p.", ch, obj, NULL, TO_CHAR );
		act( AT_MAGIC, "$n is zapped by $p.",   ch, obj, NULL, TO_ROOM );
	        
		obj_from_char( obj );
		obj = obj_to_room( obj, ch->in_room );
		oprog_zap_trigger(ch, obj);  /* mudprogs */
		if ( char_died(ch) )
		  return;
	    }
	}
    }

    return;
}


int align_compute( CHAR_DATA *gch, CHAR_DATA *victim )
{

    int align, adjustalign, mod;
    int min = -1000, max = 1000;

    adjustalign = (int) (victim->alignment/100);

    align = abs( gch->alignment + victim->alignment );
    mod   = align/400;
 
    if( mod < 1 && align != 0 )
        mod = 1;

    adjustalign *= mod;

    if( !IS_NPC( gch ) && gch->subclass == SUBCLASS_JEDI ) 
       min = 400;
    if( !IS_NPC( gch ) && gch->subclass == SUBCLASS_SITH_HUNTER )
       max = -400;
    return URANGE ( min, 
                     (int) ( gch->alignment - adjustalign ),
                     max );
}


/*
 * Calculate how much XP gch should gain for killing victim
 * Lots of redesigning for new exp system by Thoric
 */
int xp_compute( CHAR_DATA *gch, CHAR_DATA *victim )
{
    int align;
    int xp;
    int cap;

    xp	  = get_exp_worth( victim );

    align = gch->alignment - victim->alignment;

    /* bonus for attacking opposite alignment */
    if ( align >  990 || align < -990 )
	xp = (xp*5) >> 2;
    else
    /* penalty for good attacking same alignment */
    if ( gch->alignment > 300 && align < 250 )
	xp = (xp*3) >> 2;

    xp = number_range( (xp*3) >> 2, (xp*5) >> 2 );

    /* reduce exp for killing the same mob repeatedly		-Thoric */
    if ( !IS_NPC( gch ) && IS_NPC( victim ) )
    {
	int times = times_killed( gch, victim );

	if ( times >= 25 )
	   xp = MIN_EXP_WORTH;
	else
	if ( times )
	   xp = (xp * (25-times)) / 5;
    }
    /* Anti-2HourCombatAv Code :) Modified slightly by Arcturus to not 
       be as restraining, and to allow for 150 combats. original was 
       level 51, and gch->skill_level[COMBAT_ABILITY] -50 */

    if ( gch->skill_level[COMBAT_ABILITY] >= 75 )
	xp = xp / ( ( ( gch->skill_level[COMBAT_ABILITY] - 25 ) / 2 ) + 1 );    

    /* new xp cap for swreality */
    cap = exp_level( gch->skill_level[COMBAT_ABILITY]+1) - exp_level( gch->skill_level[COMBAT_ABILITY]);
    cap = UMAX( cap, 500 );
    xp = URANGE( MIN_EXP_WORTH, xp, cap );
    /* new xp cap for swreality */
/*
    xp = UMIN( xp, cap );
    xp = UMAX( MIN_EXP_WORTH, xp );
 */
    return xp;
}


/*
 * Revamped by Thoric to be more realistic
 */
void dam_message( CHAR_DATA *ch, CHAR_DATA *victim, int dam, int dt, int attacknum )
{
    char buf1[256], buf2[256], buf3[256];
    const char *vs;
    const char *vp;
    const char *attack;
    char punct;
    sh_int dampc;
    struct skill_type *skill = NULL;
    bool gcflag = FALSE;
    bool gvflag = FALSE;
    int sn, type;

    /* Stop the reflexive damages here. They don't need a message.
     */
    if( dt == TYPE_UNDEFINED && ch == victim )
       return;

    if ( ! dam )
      dampc = 0;
    else
      dampc = ( (dam * 1000) / victim->max_hit) +
              ( 50 - ((victim->hit * 50) / victim->max_hit) );

   /*		     10 * percent					*/
	 if ( dam ==      0 ) { vs = "miss";	vp = "misses";		}
    else if ( dampc <=    5 ) { vs = "bruise";vp = "bruises";}
    else if ( dampc <=   10 ) { vs = "scratch";	vp = "scratches";	}
    else if ( dampc <=   20 ) { vs = "notch";	vp = "notches";		}
    else if ( dampc <=   30 ) { vs = "rip";	vp = "rips";		}
    else if ( dampc <=   40 ) { vs = "rend";	vp = "rends";		}
    else if ( dampc <=   50 ) { vs = "shake";	vp = "shakes";		}
    else if ( dampc <=   60 ) { vs = "thrash";	vp = "thrashes";		}
    else if ( dampc <=   75 ) { vs = "mar";	vp = "mars";	}
    else if ( dampc <=   80 ) { vs = "pummel";	vp = "pummels";		}
    else if ( dampc <=   90 ) { vs = "maul";    vp = "mauls";		}
    else if ( dampc <=  125 ) { vs = "dash";vp = "dashes";	}
    else if ( dampc <=  150 ) { vs = "impair";vp = "impairs";	}
    else if ( dampc <=  250 ) { vs = "shatter";	vp = "shatters";		}
    else if ( dampc <=  500 ) { vs = "PULVERIZE";vp = "PULVERIZES";	}
    else if ( dampc <=  750 ) { vs = "VIOLATE";vp = "VIOLATES";	}
    else if ( dampc <=  1000 ) { vs = "&RRUIN&w";  vp ="&RRUINS&w";	}
    else if ( dampc <=  1500 ) { vs = "&rL&RACERATE&w"; vp = "&rL&RACERATES&w";	}
    else if ( dampc <=  2000 ) { vs = "&rD&RI&rS&RE&rM&RB&rO&RW&rE&RL&rS&w";vp = "&rD&RI&rS&RE&rM&RB&rO&RW&rE&RL&rS&w"; }
    else if ( dampc <=  3000 ) { vs = "&r*&R MANGLE&r *&w"; vp = "&r*&R MANGLES&r *&w";			}
    else if ( dampc <=  3250 ) { vs = "&R*&r* D&RISFIGURE&r *&R*&w"; vp = "&R*&r* D&RISFIGURES&r *&R*&w"; }
    else if ( dampc <=  3500 ) { vs = "&r***&R BLIGHT&r ***&w"; vp = "&r***&R BLIGHTS&r ***&w";  }
    else if ( dampc <=  3750 ) { vs = "&r*&R*&r* &RI&rM&RP&rA&RL&rE&r *&R*&r*&w"; vp = "&r*&R*&r* &RI&rM&RP&rA&RL&rE&RS&r *&R*&r*&w"; }
    else if ( dampc <=  4000 ) { vs = "&B-&R=&r D&RE&rM&RO&rL&RI&rS&RH&r =&B-&w"; vp = "&B-&R=&r D&RE&rM&RO&rL&RI&rS&RH&rE&RS&r =&B-&w"; }
    else if ( dampc <=  4500 ) { vs = "&R(&r(&R(&r S&RL&rA&RU&rG&RH&rT&RE&rR &R )&r)&R)&w";  vp = "&R(&r(&R(&r S&RL&rA&RU&rG&RH&rT&RE&rR&RS &R )&r)&R)&w"; }
    else if ( dampc <=  5000 ) { vs = "&B-&b=&B-&R DESTROY&B -&b=&B-&w"; vp = "&B-&b=&B-&R DESTROYS&B -&b=&B-&w"; }       
    else if ( dampc <=  5500 ) { vs = "&z***&r I&RNVALIDATE&z ***&w"; vp = "&z***&r I&RNVALIDATES&z ***&w"; }
    else if ( dampc <=  6000 ) { vs = "&B-&r) &RVITIATE&r (&B-&w";  vp = "&B-&r) &RVITIATES&r (&B-&w"; }
    else if ( dampc <=  6500 ) { vs = "&R*&B**&r S&RCOURGE&B **&R*&w"; vp = "&R*&B**&r S&RCOURGES&B **&R*&w"; }
    else if ( dampc <=  7000 ) { vs = "&RSHAME&W"; vp = "&RSHAMES&W"; }
    else if ( dampc <=  7500 ) { vs = "&GP&gERFORATE&W"; vp = "&GP&gERFORATES&W"; }
    else if ( dampc <=  8500 ) { vs = "&R***&r FRAG&R ***&W"; vp = "&R***&r FRAGS&R ***&W"; } 
    else                       { vs = "&zdishonor&W"; vp = "&zdishonors&W";  }


    punct   = (dampc <= 750 ) ? '.' : '!';

    if ( dam == 0 && (!IS_NPC(ch) && 
       (IS_SET(ch->pcdata->flags, PCFLAG_GAG)))) gcflag = TRUE;

    if ( dam == 0 && (!IS_NPC(victim) &&
       (IS_SET(victim->pcdata->flags, PCFLAG_GAG)))) gvflag = TRUE;

    if( dt < TYPE_HIT || dt >= TYPE_EXPLOSIVE )
        skill = get_skilltype(dt);

    if( dt >= TYPE_HIT && dt < TYPE_HERB )
    {
        sn = dt - TYPE_HIT;
        if( sn >= 0 && sn < top_weapon )
           type = weapons_table[sn]->type;
        else
        {
           sn = -1;
           type = -1;
        }
    }
    else
    {
       type = -1;
       sn = -1;
    }
    if ( type == FWEAPON_BLASTER  )	
    {    
         char sound[MAX_STRING_LENGTH];
         int vol = number_range( 20 , 80 );
         
         sprintf( sound , "!!SOUND(blaster.wav P=100 V=%d) \n\r" , vol );
         sound_to_room(ch->in_room, sound);
    }
    
    if ( sn != -1 )
    {   /* Weapon based attack */
        attack      = weapons_table[sn]->attackmsg[attacknum];
/*
        if( is_wielding_poisoned( ch ) )
        {
           sprintf( buf1, "$n's poisoned %s %s $N &W[&R%d&W]%c", attack, vp, dam, punct );
           sprintf( buf2, "Your poisoned %s %s $N &W[&R%d&W]%c", attack, vp, dam, punct );
           sprintf( buf3, "$n's poisoned %s %s you &W[&R%d&W]%c", attack, vp, dam, punct );
        }
        else
        {
 */
           sprintf( buf1, "$n's %s %s $N &W[&R%d&W]%c", attack, vp, dam, punct );
           sprintf( buf2, "Your %s %s $N &W[&R%d&W]%c", attack, vp, dam, punct );
           sprintf( buf3, "$n's %s %s you &W[&R%d&W]%c", attack, vp, dam, punct );
//        }
    }
    else
    {
	if ( skill )
	{
            if( skill->noun_damage && skill->noun_damage[0] != '\0' )
  	       attack = skill->noun_damage;
            else
               attack = "hit";
            sprintf( buf1, "$n's %s %s $N &W[&R%d&W]%c", attack, vp, dam, punct );
            sprintf( buf2, "Your %s %s $N &W[&R%d&W]%c", attack, vp, dam, punct );
            sprintf( buf3, "$n's %s %s you &W[&R%d&W]%c", attack, vp, dam, punct );
            /* Spells already have this message from successful_casting */
            if( skill->type != SKILL_SPELL )
            {
  	       if ( dam == 0 )
	       {  
	   	   bool found = FALSE;

	  	   if ( skill->miss_char && skill->miss_char[0] != '\0' )
		   {
		      act( AT_HIT, skill->miss_char, ch, NULL, victim, TO_CHAR );
		      found = TRUE;
		   }
		   if ( skill->miss_vict && skill->miss_vict[0] != '\0' )
		   {
		      act( AT_HITME, skill->miss_vict, ch, NULL, victim, TO_VICT );
		      found = TRUE;
		   }
		   if ( skill->miss_room && skill->miss_room[0] != '\0' )
	  	   {
		      act( AT_ACTION, skill->miss_room, ch, NULL, victim, TO_NOTVICT );
		      found = TRUE;
		   }

	       }
	       else
	       {
	  	   if ( skill->hit_char && skill->hit_char[0] != '\0' )
		     act( AT_HIT, skill->hit_char, ch, NULL, victim, TO_CHAR );
		   if ( skill->hit_vict && skill->hit_vict[0] != '\0' )
		     act( AT_HITME, skill->hit_vict, ch, NULL, victim, TO_VICT );
	  	   if ( skill->hit_room && skill->hit_room[0] != '\0' )
		     act( AT_ACTION, skill->hit_room, ch, NULL, victim, TO_NOTVICT );
	       }
            }
	}
        else /* No other choice */
        {
           sprintf( buf1, "$n %s $N%c",  vp, punct );
           sprintf( buf2, "Your hit %s $N &W[&R%d&W]%c",   vp, dam, punct );
           sprintf( buf3, "$n %s you%c [%d]", vp, punct, dam );
        }
    }
    if( ch != victim )
    {
       act( AT_ACTION, buf1, ch, NULL, victim, TO_NOTVICT );
       if (!gcflag) act( AT_HIT, buf2, ch, NULL, victim, TO_CHAR );
       if (!gvflag) act( AT_HITME, buf3, ch, NULL, victim, TO_VICT );
    }
    return;
}


void do_kill( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;

    one_argument( argument, arg );

    if ( arg[0] == '\0' )
    {
	send_to_char( "Kill whom?\n\r", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "They aren't here.\n\r", ch );
	return;
    }

    if ( !IS_NPC(victim) && !IS_NPC(ch))
    {
	    send_to_char( "You must MURDER a player.\n\r", ch );
	    return;
    }

    if ( victim == ch )
    {
	send_to_char( "You hit yourself.  Ouch!\n\r", ch );
	return;
    }
    if ( is_safe( ch, victim ) )
	return;

    if ( IS_AFFECTED(ch, AFF_CHARM) && ch->master == victim )
    {
        act( AT_PLAIN, "$N is your beloved master.", ch, NULL, victim, TO_CHAR );
	return;
    }
    if(!IS_NPC(ch))
    {
       if (IS_SET(ch->pcdata->flags, PCFLAG_BOUND))
       {
          send_to_char("You are a little bound up at the moment.\n\r",ch);
          return;
       }
    }

    if ( ch->position == POS_FIGHTING )
    {
	send_to_char( "You do the best you can!\n\r", ch );
	return;
    }

    WAIT_STATE( ch, 1 * PULSE_VIOLENCE );
    ch->balance  = MAX_BALANCE;
    ch->priority = MIN_PRIORITY;
    one_hit( ch, victim, TYPE_UNDEFINED );
    return;
}



void do_murde( CHAR_DATA *ch, char *argument )
{
    send_to_char( "If you want to MURDER, spell it out.\n\r", ch );
    return;
}



void do_murder( CHAR_DATA *ch, char *argument )
{
    char arg[MAX_INPUT_LENGTH];
    CHAR_DATA *victim;

    one_argument( argument, arg );
    if(IS_NPC(ch))
    {
        send_to_char("Your a mob, use kill.\n\r", ch);
        return;
    }
    if ( arg[0] == '\0' )
    {
	send_to_char( "Murder whom?\n\r", ch );
	return;
    }

    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "They aren't here.\n\r", ch );
	return;
    }

    if ( victim == ch )
    {
	send_to_char( "If you really want to do that, use suicide.\n\r", ch );
	return;
    }

    if ( is_safe( ch, victim ) )
       return;
        
    if ( IS_AFFECTED(ch, AFF_CHARM) ) 
    {
      if ( ch->master == victim )
      {
        act( AT_PLAIN, "$N is your beloved master.", ch, NULL, victim, TO_CHAR );
	return;
      }
    }
    if(!IS_NPC(ch))
    {
       if (IS_SET(ch->pcdata->flags, PCFLAG_BOUND))
       {
          send_to_char("You are a little bound up at the moment.\n\r", ch);
          return;
       }
    }

    if ( ch->position == POS_FIGHTING )
    {
	send_to_char( "You do the best you can!\n\r", ch );
	return;
    }

    if ( !IS_SET(ch->pcdata->flags, PCFLAG_DEADLY) )
    {
      SET_BIT( ch->pcdata->flags, PCFLAG_DEADLY );
    }
        
    WAIT_STATE( ch, 1 * PULSE_VIOLENCE );
    ch->balance  = MAX_BALANCE;
    ch->priority = MIN_PRIORITY;
    one_hit( ch, victim, TYPE_UNDEFINED );
    return;
}

bool in_arena( CHAR_DATA *ch )
{

if ( !str_cmp( ch->in_room->area->filename, "arena.are" ) )
  return TRUE;

if ( ch->in_room->vnum < 29 || ch->in_room->vnum > 43 )
  return FALSE;

return TRUE;
}


void do_flee( CHAR_DATA *ch, char *argument )
{
    ROOM_INDEX_DATA *was_in;
    ROOM_INDEX_DATA *now_in;
    char buf[MAX_STRING_LENGTH];
    int attempt;
    sh_int door;
    EXIT_DATA *pexit;

    if ( !who_fighting( ch ) )
    {
	if ( ch->position == POS_FIGHTING )
	{
	  if ( ch->mount )
	    ch->position = POS_MOUNTED;
	  else
	    ch->position = POS_STANDING;
	}
	send_to_char( "You aren't fighting anyone.\n\r", ch );
	return;
    }

    if( is_affected( ch, gsn_berserk ) )
    {
        send_to_char( "Flee during the maelstrom of battle? Never!\n\r", ch );
        return;
    }
    
    if( is_affected( ch, gsn_entangling_throw ) )
    {
        send_to_char( "You're a little busy with the rope around you right now!\n\r", ch );
        return;
    }

    if ( ch->move <= 0 )
    {
	send_to_char( "You're too exhausted to flee from combat!\n\r", ch );
	return;
    }

    /* No fleeing while stunned. - Narn */
    if ( ch->position < POS_FIGHTING )
	return; 

    was_in = ch->in_room;
    for ( attempt = 0; attempt < 8; attempt++ )
    {

	door = number_door( );
	if ( ( pexit = get_exit(was_in, door) ) == NULL
	||   !pexit->to_room
	|| ( IS_SET(pexit->exit_info, EX_CLOSED)
	&&   !IS_AFFECTED( ch, AFF_PASS_DOOR ) )
	|| ( IS_NPC(ch)
	&&   IS_SET(pexit->to_room->room_flags, ROOM_NO_MOB) ) )
	    continue;
 
        affect_strip ( ch, gsn_sneak );
        REMOVE_BIT   ( ch->affected_by, AFF_SNEAK );
	if ( ch->mount && ch->mount->fighting )
	    stop_fighting( ch->mount, TRUE );
	move_char( ch, pexit, 0 );
	if ( ( now_in = ch->in_room ) == was_in )
	    continue;

	ch->in_room = was_in;
	act( AT_FLEE, "$n runs for cover!", ch, NULL, NULL, TO_ROOM );
	ch->in_room = now_in;
	act( AT_FLEE, "$n glances around for signs of pursuit.", ch, NULL, NULL, TO_ROOM );
        sprintf(buf, "You run for cover!");
        send_to_char( buf, ch );

	stop_fighting( ch, TRUE );
	return;
    }

    sprintf(buf, "You attempt to run for cover!");
    send_to_char( buf, ch );
    WAIT_STATE( ch, PULSE_VIOLENCE );
    return;
}

bool get_cover( CHAR_DATA *ch )
{
    ROOM_INDEX_DATA *was_in;
    ROOM_INDEX_DATA *now_in;
    int attempt;
    sh_int door;
    EXIT_DATA *pexit;

    if ( !who_fighting( ch ) )
	return FALSE;

    if ( ch->position < POS_FIGHTING )
	return FALSE; 

    was_in = ch->in_room;
    for ( attempt = 0; attempt < 10; attempt++ )
    {

	door = number_door( );
	if ( ( pexit = get_exit(was_in, door) ) == NULL
	||   !pexit->to_room
	|| ( IS_SET(pexit->exit_info, EX_CLOSED)
	&&   !IS_AFFECTED( ch, AFF_PASS_DOOR ) )
	|| ( IS_NPC(ch)
	&&   IS_SET(pexit->to_room->room_flags, ROOM_NO_MOB) ) )
	    continue;
 
        affect_strip ( ch, gsn_sneak );
        REMOVE_BIT   ( ch->affected_by, AFF_SNEAK );
	if ( ch->mount && ch->mount->fighting )
	    stop_fighting( ch->mount, TRUE );
	move_char( ch, pexit, 0 );
	if ( ( now_in = ch->in_room ) == was_in )
	    continue;

	ch->in_room = was_in;
	act( AT_FLEE, "$n sprints for cover!", ch, NULL, NULL, TO_ROOM );
	ch->in_room = now_in;
	act( AT_FLEE, "$n spins around and takes aim.", ch, NULL, NULL, TO_ROOM );

	stop_fighting( ch, TRUE );

	return TRUE;
    }

    return FALSE;
}



void do_sla( CHAR_DATA *ch, char *argument )
{
    send_to_char( "If you want to SLAY, spell it out.\n\r", ch );
    return;
}



void do_slay( CHAR_DATA *ch, char *argument )
{
    CHAR_DATA *victim;
    char arg[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];

    argument = one_argument( argument, arg );
    one_argument( argument, arg2 );
    if ( arg[0] == '\0' )
    {
	send_to_char( "Slay whom?\n\r", ch );
	return;
    }
    if ( ( victim = get_char_room( ch, arg ) ) == NULL )
    {
	send_to_char( "They aren't here.\n\r", ch );
	return;
    }

    if ( !str_cmp( victim->name, "Lajos" ) ||  !str_cmp( victim->name, "Soul" ) )
    {
        send_to_char( "You failed.\n\r", ch );
        act( AT_LBLUE, "$n has tried to kill you.", ch, NULL, victim, TO_VICT    );
        return;
    }

    if ( ch == victim )
    {
	send_to_char( "Use suicide to delete your character.\n\r", ch );
        return;
    }

    if ( (!IS_NPC(victim) 
    && ( get_trust( ch ) < 103 || get_trust( ch ) < get_trust( victim ) )))
    {
	send_to_char( "You failed.\n\r", ch );
	return;
    }
    if ( !str_cmp( arg2, "immolate" ) )
    {
      act( AT_FIRE, "Your fireball turns $N into a blazing inferno.",  ch, NULL, victim, TO_CHAR    );
      act( AT_FIRE, "$n releases a searing fireball in your direction.", ch, NULL, victim, TO_VICT    );
      act( AT_FIRE, "$n points at $N, who bursts into a flaming inferno.",  ch, NULL, victim, TO_NOTVICT );
    }
    else if( !str_cmp( arg2, "napalm" ) )
    {
      act( AT_FIRE, "$n signals for an air strike.", ch, NULL, victim, TO_ROOM );
      act( AT_FIRE, "You signal in for an air strike.", ch, NULL, victim, TO_CHAR );
      act( AT_FIRE, "Skipray blastboats soar overhead and acquires their target.", ch, NULL, victim, TO_ROOM );
      act( AT_FIRE, "Your skipray blastboats soar overhead and acquires $N as their target.", ch, NULL, victim, TO_CHAR );
      act( AT_FIRE, "There is a quick drop with a sudden stop as $N is burned alive by napalm.", ch, NULL, victim, TO_NOTVICT );
      act( AT_FIRE, "There is a quick drop with a sudden stop as $N is burned alive by your napalm.", ch, NULL, victim, TO_CHAR );
      act( AT_FIRE, "With a quick drop and a sudden stop your flesh is seared from the inside out.", ch, NULL, victim, TO_VICT );
    } 
    else if ( !str_cmp( arg2, "shatter" ) )
    {
      act( AT_LBLUE, "You freeze $N with a glance and shatter the frozen corpse into tiny shards.",  ch, NULL, victim, TO_CHAR    );
      act( AT_LBLUE, "$n freezes you with a glance and shatters your frozen body into tiny shards.", ch, NULL, victim, TO_VICT    );
      act( AT_LBLUE, "$n freezes $N with a glance and shatters the frozen body into tiny shards.",  ch, NULL, victim, TO_NOTVICT );
    }

    else if ( !str_cmp( arg2, "armageddon" ) )
    {
      act( AT_WHITE, "&c&CYou release the wrath of the heavens upon $N", ch, NULL, victim, TO_CHAR );
      act( AT_WHITE, "&C&c$n strikes you down with a fiery bolt of fury!", ch, NULL, victim, TO_VICT );
      act( AT_WHITE, "&zWith a fiery blast from the heavens, $n releases a volley of brimstone at $N!", ch, NULL, victim, TO_NOTVICT );
    }

    else if ( !str_cmp( arg2, "demon" ) )
    {
      act( AT_IMMORT, "You gesture, and a slavering demon appears.  With a horrible grin, the",  ch, NULL, victim, TO_CHAR );
      act( AT_IMMORT, "foul creature turns on $N, who screams in panic before being eaten alive.",  ch, NULL, victim, TO_CHAR );
      act( AT_IMMORT, "$n gestures, and a slavering demon appears.  The foul creature turns on",  ch, NULL, victim, TO_VICT );
      act( AT_IMMORT, "you with a horrible grin.   You scream in panic before being eaten alive.",  ch, NULL, victim, TO_VICT );
      act( AT_IMMORT, "$n gestures, and a slavering demon appears.  With a horrible grin, the",  ch, NULL, victim, TO_NOTVICT );
      act( AT_IMMORT, "foul creature turns on $N, who screams in panic before being eaten alive.",  ch, NULL, victim, TO_NOTVICT );
    }

    else if ( !str_cmp( arg2, "pounce" ) && get_trust(ch) >= LEVEL_ASCENDANT )
    {
      act( AT_BLOOD, "Leaping upon $N with bared fangs, you tear open $S throat and toss the corpse to the ground...",  ch, NULL, victim, TO_CHAR );
      act( AT_BLOOD, "In a heartbeat, $n rips $s fangs through your throat!  Your blood sprays and pours to the ground as your life ends...", ch, NULL, victim, TO_VICT );
      act( AT_BLOOD, "Leaping suddenly, $n sinks $s fangs into $N's throat.  As blood sprays and gushes to the ground, $n tosses $N's dying body away.",  ch, NULL, victim, TO_NOTVICT );
    }

    else if ( !str_cmp( arg2, "slit" ) && get_trust(ch) >= LEVEL_ASCENDANT )
    {
      act( AT_BLOOD, "You calmly slit $N's throat.", ch, NULL, victim, TO_CHAR );
      act( AT_BLOOD, "$n reaches out with a clawed finger and calmly slits your throat.", ch, NULL, victim, TO_VICT );
      act( AT_BLOOD, "$n calmly slits $N's throat.", ch, NULL, victim, TO_NOTVICT );
    }

    else if ( !str_cmp( arg2, "smite" ) )
    {
      act( AT_LBLUE, "You reach out and smite $N with a holy bolt from your hand!",  ch, NULL, victim, TO_CHAR    );
      act( AT_LBLUE, "$n reaches out and smites you with a wave of his hand!", ch, NULL, victim, TO_VICT    );
      act( AT_LBLUE, "$n stretches his arm and smites $N with a wave of his hand!",  ch, NULL, victim, TO_NOTVICT );
    }

    else if ( !str_cmp( arg2, "shotokan" ) )
    {
      act( AT_IMMORT, "&Ryou casually extend your hand and tear $N's throat out. They didn't see that one coming!", ch, NULL, victim, TO_CHAR );
      act( AT_IMMORT, "&zThe cold wind blows amongst the icy reeds. You have been touched by death.", ch, NULL, victim, TO_VICT );
      act( AT_IMMORT, "&rWith a clawed grasp, $n has struck $N with the touch of death. There could only be but one outcome.", ch, NULL, victim, TO_NOTVICT );
    }
    

    else if ( !str_cmp( arg2, "scourge" ) )
    {
      act(AT_IMMORT, "&RYou jam a spearhand into $N's belly and tear $S entrails out, and proceed to flog his dying body with them.", ch, NULL, victim, TO_CHAR );
      act(AT_IMMORT, "&R$n moves with a blinding speed as $e spears $s hand through your guts, and tears out your entrails. Your last moments are spent watching $m flog your falling body with them like a whip.", ch, NULL, victim, TO_VICT );   
      act(AT_IMMORT, "&R$n suddenly pierces $s hand through $N's belly and tears free $S intestines, flogging $M over the head with $S eviscerated entrails.", ch, NULL, victim, TO_NOTVICT );
    }

    else if ( !str_cmp( arg2, "decapitate" ) )
    {
     act(AT_IMMORT, "&RWith the fury of the shinobi you hack off $N's head and chop $S limbs into quarters.", ch, NULL, victim, TO_CHAR );
     act(AT_IMMORT, "&RYour decapitated head falls to the ground in shock of your last moments, witnessing $n dice and quarter your limbs into nothing but bloodied stubs and chunks.", ch, NULL, victim, TO_VICT ); 
     act(AT_IMMORT, "&R$n furiously slices through $N in a storm of twelve slashes, before $E falls apart and $S decapitated head drops in the splurts of cascading blood from every dissected limb.\n\r", ch, NULL, victim, TO_NOTVICT ); 
     act(AT_IMMORT, "&zThe light fades from $S eyes as $N's jaw gradually drops in awe of $S own body falling to pieces before $E finally expires.", ch, NULL, victim, TO_NOTVICT );
     }     
    
     else if ( !str_cmp(arg2, "implode" ) )
    {
     act(AT_IMMORT, "&BYou bend the laws of physics with your mind and implode $N's organs.", ch, NULL, victim, TO_CHAR );
     act(AT_IMMORT, "&RYour body warps and distorts before $n implodes your skull, crushing each of your organs.", ch, NULL, victim, TO_VICT );
     act(AT_IMMORT, "&R$N seizes as $S skull suddenly squishes inward and $S entrails stream out from $n's sheer will.", ch, NULL, victim, TO_NOTVICT );    
     act(AT_IMMORT, "&rYards of intestines and splintery, crumbling bones splatter across you from $N's final remains.", ch, NULL, victim, TO_NOTVICT );
    }

     else if ( !str_cmp(arg2, "eviscerate" ) )
    {
     act(AT_IMMORT, "&RYou jam your fingertips deep into $N's gut, shredding out $S intestines and holding them up to $S horrified eyes.", ch, NULL, victim, TO_CHAR );   
     act(AT_IMMORT, "&rA splitting pain juts through your belly as $n tears out your entrails and shakes them in $s bloodied fist before your face with an innocuous smile.", ch, NULL, victim, TO_VICT );
     act(AT_IMMORT, "&r$N wrenches over in agony as $n shreds out $S intestines and holds them to $S face in a gory mass of bloodied gray tissue.", ch, NULL, victim, TO_NOTVICT ); 
    }
     else
    {
      act( AT_IMMORT, "You slay $N in cold blood!",  ch, NULL, victim, TO_CHAR    );
      act( AT_IMMORT, "$n slays you in cold blood!", ch, NULL, victim, TO_VICT    );
      act( AT_IMMORT, "$n slays $N in cold blood!",  ch, NULL, victim, TO_NOTVICT );
    }
    set_cur_char(victim);
    raw_kill( ch, victim );
    return;
}

int get_attack (CHAR_DATA *ch, int sn )
{
   int style = 0; /* This will be the case until we develop real styles */
   int x;
   int attacks[MAX_WEAPON_MSG];
   int top_attack = 0;
   int skill = 0;
   int prof = 0;
   int chosen = 0;

   if( sn < 0 || sn >= top_weapon )
      return 0;
   switch(weapons_table[sn]->type)
   {  /* Some gsns used multiples times. */
   default:                     skill    = -1;                  break;
   case FWEAPON_NONE:           skill    = gsn_unarmed;         break;
   case FWEAPON_AXE:            skill    = gsn_vibroaxes;       break;
   case FWEAPON_BLADE:          skill    = gsn_vibro_blades;    break;
   case FWEAPON_LIGHTSABER:     skill    = gsn_lightsabers;     break;
   case FWEAPON_WHIP:           skill    = gsn_whip;            break;
   case FWEAPON_SLUGTHROWER:    skill    = gsn_slugthrowers;    break;
   case FWEAPON_BLASTER:        skill    = gsn_blasters;        break;
   case FWEAPON_FLAMETHROWER:   skill    = gsn_flamethrowers;   break;
   case FWEAPON_BLUDGEON:       skill    = gsn_bludgeons;       break;
   case FWEAPON_BOWCASTER:      skill    = gsn_bowcasters;      break;
   case FWEAPON_SWORD:          skill    = gsn_swords;          break;
   case FWEAPON_SPEAR:          skill    = gsn_force_pikes;     break;
   }
   if( skill == -1 )
      prof = 0;
   else
      prof = IS_NPC(ch) ? ch->top_level : get_skill_percent( ch, skill);
   for( x = 0; x < weapons_table[sn]->top_weapon_msg; x++ )
   {
      /* Find the qualifying attacks */
      if( weapons_table[sn]->priority_req[x] <= ch->priority 
      &&  weapons_table[sn]->balance_req[x]  <= ch->balance
      &&  weapons_table[sn]->skill_req[x]    <= prof
      &&  weapons_table[sn]->style[x]        == style )
         attacks[top_attack++] = x;
   }
   if( top_attack == 0 )
      chosen = 0; /* first attack is default no matter what. */
   else if( top_attack == 1 )
      chosen = attacks[0];
   else
  {
      top_attack = number_range( 1, top_attack ) - 1;
      chosen = attacks[top_attack];
   }
   ch->balance  = URANGE( MIN_BALANCE, ch->balance + weapons_table[sn]->balance_shift[chosen], MAX_BALANCE );
   ch->priority = URANGE( MIN_PRIORITY, ch->priority + weapons_table[sn]->priority_shift[chosen], MAX_PRIORITY ); 
   return chosen;
}

void do_attack_progression( CHAR_DATA *ch, char *argument )
{
   int style, req_style; 
   int attacks[MAX_WEAPON_MSG];
   int top_attack = 0;
   int sn;
   char arg1[MAX_INPUT_LENGTH];
   bool generic = TRUE;
   int balance;
   int priority;
   int current_attack;
   int x;
   argument = one_argument(argument, arg1);

   if( arg1[0] == '\0' )
   {
      send_to_char( "Invalid weapon.\n\r", ch );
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
   if( argument && argument[0] != '\0' && is_number( argument ) )
      req_style = atoi(argument);
   else
      req_style = -1;
   if( req_style > -1 )
      generic = FALSE;
   else
      req_style = -1;
   if( req_style == -1 )  
      ch_printf( ch, "&w&zAttack progression for: &B%s\n\r\n\r", weapons_table[sn]->name );
   else
      ch_printf( ch, "&w&zAttack progression for: &B%s &w&zStyle: &B%d\n\r\n\r", weapons_table[sn]->name, req_style );

   /* Filter down based on priority and balance */
   for( current_attack = 0; current_attack < weapons_table[sn]->top_weapon_msg; current_attack++ )
   {
      if( req_style != -1 )
      {
         style = req_style;
         if( req_style != weapons_table[sn]->style[current_attack] )
            continue;
      }
      else
         style = weapons_table[sn]->style[current_attack];
      balance  = URANGE( MIN_BALANCE,  MAX_BALANCE + weapons_table[sn]->balance_shift[current_attack], MAX_BALANCE );
      priority = URANGE( MIN_PRIORITY, MAX_PRIORITY + weapons_table[sn]->priority_shift[current_attack], MAX_PRIORITY );
      ch_printf( ch, "&w&zSN&w: &B%d &w&zStyle&w: &B %d &w&zAttackMsg&w: &B%s\n\r&w&zAssuming MAX_BALANCE and MAX_PRIORITY.\n\r", current_attack, style, weapons_table[sn]->attackmsg[current_attack] );
      top_attack = 0;
      for( x = 0; x < weapons_table[sn]->top_weapon_msg; x++ )
      {
         if( weapons_table[sn]->priority_req[x] <= priority 
         &&  weapons_table[sn]->balance_req[x]  <= balance
         &&  weapons_table[sn]->style[x]        == style )
             attacks[top_attack++] = x;
      }
      for( x = 0; x < top_attack; x++ )
      {
         ch_printf( ch, "&w&z- &B%-18s", weapons_table[sn]->attackmsg[attacks[x]] );
         if( (x+1) %4 == 0 ) 
            ch_printf( ch, "\n\r" );               
      }
      if( x % 4 != 0 )
         ch_printf( ch, "\n\r" );
      top_attack = 0;
      balance    = URANGE( MIN_BALANCE, weapons_table[sn]->balance_req[current_attack]+ weapons_table[sn]->balance_shift[current_attack], MAX_BALANCE );
      priority   = URANGE( MIN_PRIORITY, weapons_table[sn]->priority_req[current_attack] + weapons_table[sn]->priority_shift[current_attack], MAX_PRIORITY );
      ch_printf( ch, "&w&zAssuming minimum requirements.\n\r" );
      for( x = 0; x < weapons_table[sn]->top_weapon_msg; x++ )
      {
         if( weapons_table[sn]->priority_req[x] <= priority
         &&  weapons_table[sn]->balance_req[x]  <= balance
         &&  weapons_table[sn]->style[x]        == style )
             attacks[top_attack++] = x;
      }
      for( x = 0; x < top_attack; x++ )
      {
         ch_printf( ch, "&w&z- &B%-18s", weapons_table[sn]->attackmsg[attacks[x]] );
         if( (x+1) %4 == 0 )
            ch_printf( ch, "\n\r" );
      }
      ch_printf( ch, "\n\r\n\r" );
   }
   return;
} 

